#include "actor_assets.h"
#include "engine/graphics.h"
#include "terrain_assets.h"
#include <string.h>

static unsigned word(const uint8_t *p) {
  return p[0] + 256u * p[1];
}

static unsigned load_pose(const uint8_t *bank, unsigned address, SpritePart *parts,
                          unsigned capacity, bool *large) {
  if(address < 0x8000) return 0;
  unsigned offset = address - 0x8000;
  *large = bank[offset++] & 1;
  for(unsigned i = 0; offset < 0x8000; i++, offset += 4) {
    const uint8_t *part = bank + offset;
    if(part[0] == 0x80) return i;
    if(offset > 0x7ffc || i >= capacity) return 0;
    parts[i] = (SpritePart){
      .dy = (int8_t)part[0], .tile = part[1],
      .attributes = part[2], .dx = (int8_t)part[3]
    };
  }
  return 0;
}

bool load_actor_assets(ActorAssets *assets, const uint8_t *rom, size_t size) {
  if(!rom || size != 0x100000) return false;
  *assets = (ActorAssets){0};
  const uint8_t *bank2 = rom + 2 * 0x8000;
  for(unsigned i = 0; i < POSE_COUNT; i++) {
    unsigned address = word(bank2 + 0x2264 + 2*i);
    if(load_pose(bank2, address, assets->parts[i], PARTS_PER_POSE,
                 &assets->large[i]) != PARTS_PER_POSE) return false;
  }
  for(unsigned i = 0; i < WORLD_POSES; i++) {
    unsigned address = word(bank2 + 0x2e + 2*i);
    assets->worldCounts[i] = load_pose(bank2, address, assets->worldParts[i],
                                      WORLD_PART_LIMIT, &assets->worldLarge[i]);
    if(!assets->worldCounts[i]) return false;
  }

  /* $02:806C points into a contiguous set of pose lists at $02:80E0. */
  for(unsigned i = 0; i < WALKER_TYPES; i++) {
    unsigned address = word(bank2 + 0x6c + 2*i);
    if(address < 0x80e0 || address >= 0x826a || address % 2) return false;
    assets->walkerStart[i] = (address - 0x80e0) / 2;
    if(i && assets->walkerStart[i] <= assets->walkerStart[i-1]) return false;
  }
  assets->walkerStart[WALKER_TYPES] = WALKER_POSES;
  for(unsigned i = 0; i < WALKER_POSES; i++) {
    ActorPose *pose = &assets->walkerPoses[i];
    pose->parts = assets->walkerParts[i];
    pose->count = load_pose(bank2, word(bank2 + 0xe0 + 2*i),
                            assets->walkerParts[i], WORLD_PART_LIMIT, &pose->large);
    if(!pose->count) return false;
  }

  /* Three entry points into one pointer list. The opening selects index
   * 0x83 from the first base, beyond the second base. */
  for(unsigned i = 0; i < ACTOR_PALETTES; i++)
    if(!actor_palette(&assets->palettes[i], rom, i)) return false;
  return true;
}

bool decode_actor(Actor *actor, const ActorAssets *assets, const uint8_t record[4],
                  uint8_t pose) {
  uint8_t flags = record[0];
  pose &= 0x7f;
  if(!(flags & 0x80) || pose >= POSE_COUNT) return false;
  /* The first two dispatch paths use the same palette table. */
  unsigned index = record[1];
  if(!(flags & 0x60)) {
    if(flags & 0x10) index += (0xa356 - 0xa284) / 2;
    else index = (index & 0x7f) + (0xa398 - 0xa284) / 2;
  }
  if(index >= ACTOR_PALETTES) return false;
  *actor = (Actor){
    .x = record[3], .y = record[2], .alternateTiles = flags & 1,
    .paletteIndex = (flags >> 1) & 7,
    .palette = &assets->palettes[index],
    .pose = {assets->parts[pose], PARTS_PER_POSE, assets->large[pose]}
  };
  return true;
}

static bool make_walker(Walker *walker, const ActorAssets *assets, unsigned kind,
                        WorldPoint position, unsigned frame) {
  if(kind >= WALKER_TYPES) return false;
  unsigned first = assets->walkerStart[kind];
  *walker = (Walker){.position=position, .poses=assets->walkerPoses+first,
                     .poseCount=assets->walkerStart[kind+1]-first, .frame=frame};
  return true;
}

bool draw_field_objects(ActorFrame *frame, const ActorAssets *assets, const FieldObjects *field,
                        WorldView view, unsigned tick) {
  WorldActor scenery[WORLD_SLOTS] = {0};
  ActorPose poses[WORLD_SLOTS];
  Walker walkers[WALKER_SLOTS] = {0};
  for(unsigned i = 0; i < WORLD_SLOTS; i++) {
    const WorldObject *object = &field->objects[i];
    if(!object->occupied) continue;
    unsigned kind = object->kind;
    if(kind >= WORLD_POSES) return false;
    poses[i] = (ActorPose){assets->worldParts[kind], assets->worldCounts[kind],
                           assets->worldLarge[kind]};
    scenery[i] = (WorldActor){object->position, &poses[i]};
  }
  for(unsigned i = 0; i < WALKER_SLOTS; i++) {
    const WorldObject *actor = &field->walkers[i];
    if(!actor->occupied) continue;
    if(!make_walker(&walkers[i], assets, actor->kind, actor->position, field->walkerFrames[i]))
      return false;
    walkers[i].fixed = field->fixedWalkers[i];
  }
  unsigned start = frame->count;
  draw_world(frame, scenery, view);
  if(draw_walkers(frame, walkers, view.camera, tick)) return true;
  frame->count = start;
  return false;
}

static Actor screen_actor(const ActorAssets *assets, unsigned palette, unsigned index,
                          unsigned pose, WorldPoint position) {
  return (Actor){
    .palette=&assets->palettes[palette], .paletteIndex=index,
    .pose={assets->parts[pose], PARTS_PER_POSE, assets->large[pose]},
    .alternateTiles=true, .x=position.x, .y=position.y
  };
}

bool load_opening_pair(Actor pair[2], const ActorAssets *assets) {
  if(!pair || !assets) return false;
  pair[0] = screen_actor(assets, 0, 5, 0, (WorldPoint){192,112});
  pair[1] = screen_actor(assets, 1, 4, 1, (WorldPoint){64,112});
  return true;
}

bool replace_screen_leader(StoryCast *cast, const ActorAssets *assets, StoryCommand cue) {
  if(!cast || !assets || cue.op != STORY_REPLACE_SCREEN_LEADER ||
     cue.position.x > 255 || cue.position.y > 255) return false;
  cast->screen[0] = screen_actor(assets, 0, 0, 2, cue.position);
  cast->visible[0] = true;
  return true;
}

bool show_screen_actor(StoryCast *cast, const ActorAssets *assets, StoryCommand cue) {
  if(!cast || !assets || cue.op != STORY_SHOW_SCREEN_ACTOR || cue.value >= ACTOR_PALETTES ||
     cue.target >= POSE_COUNT || cue.detail >= ACTOR_SLOTS ||
     cue.position.x > 255 || cue.position.y > 255) return false;
  unsigned slot = 0;
  while(slot < ACTOR_SLOTS && cast->visible[slot]) slot++;
  if(slot == ACTOR_SLOTS) return false;
  cast->screen[slot] = screen_actor(assets, cue.value, cue.detail, cue.target, cue.position);
  cast->visible[slot] = true;
  return true;
}

bool draw_story_cast(ActorFrame *frame, const ActorAssets *assets, const StoryCast *cast,
                     WorldPoint camera, unsigned tick, bool sharePalette) {
  if(!frame || !assets || !cast) return false;
  WorldActor scenery[WORLD_SLOTS] = {0};
  ActorPose poses[4];
  for(unsigned i = 0; i < 4 && cast->scenery[i].occupied; i++) {
    unsigned kind = cast->scenery[i].kind;
    if(kind >= WORLD_POSES) return false;
    poses[i] = (ActorPose){assets->worldParts[kind], assets->worldCounts[kind],
                           assets->worldLarge[kind]};
    scenery[i] = (WorldActor){cast->scenery[i].position, &poses[i]};
  }
  Walker walkers[WALKER_SLOTS] = {0};
  for(unsigned i = 0; i < SCENE_ACTORS; i++) {
    const SceneActor *actor = &cast->actors[i];
    if(!actor->present) break;
    if(!make_walker(&walkers[i], assets, actor->kind, actor->motion.position,
                    actor->fixed ? actor->pose : 2u*actor->motion.facing)) return false;
    walkers[i].fixed = actor->fixed;
    walkers[i].primaryTiles = actor->primaryTiles;
  }
  unsigned start = frame->count;
  if(!draw_walkers(frame, walkers, camera, tick)) {
    frame->count = start;
    return false;
  }
  draw_world(frame, scenery, (WorldView){.camera=camera});
  const Actor *slots[ACTOR_SLOTS] = {0};
  for(unsigned i = 0; i < ACTOR_SLOTS; i++)
    if(cast->visible[i]) slots[i] = &cast->screen[i];
  draw_actors(frame, slots, sharePalette, cast->sharedPalette);
  return true;
}

bool select_field_appearance(FieldAppearance *look, const uint8_t *rom, unsigned map,
                             int building, const StoryCursor *event, bool keepPlayer) {
  if(!look || !rom) return false;
  FieldAppearance next = *look;
  bool indoors = building >= 0;
  bool scripted = event && !event->ended && event->event != 72;
  /* $00:877E keeps scripted sets unless an override requests a reload.
   * Event 72 uses the ordinary field selection path. */
  bool replace = next.overridePlayer && (scripted || (!indoors && !keepPlayer));
  if(replace) next.playerArt = next.playerKind = next.replacement;
  if(!scripted || replace) {
    if(indoors) {
      if(building >= BUILDING_COUNT) return false;
      next.fieldArt = rom[0x104e4+building];
    } else {
      if(map >= MAP_COUNT) return false;
      if(!replace && !keepPlayer) next.playerArt = next.playerKind = rom[0x10484+2*map];
      next.fieldArt = rom[0x10485+2*map];
    }
  }
  if(next.playerArt >= FIELD_ART_SETS || next.fieldArt >= FIELD_ART_SETS) return false;
  *look = next;
  return true;
}

static size_t sprite_block(const uint8_t *rom, unsigned id, uint8_t *tiles,
                           size_t capacity, unsigned *destination) {
  if(id >= 43) return 0;
  const uint8_t *entry = rom+0x103c4+4*id;
  unsigned offset = word(entry);
  const uint8_t *block = lorom_span(rom, 0x0f0000 + offset, 2);
  if(!block) return 0;
  size_t length = unpack_graphics(block, 65536-offset, tiles, capacity);
  if(!length || !interleave_tiles(tiles, length)) return 0;
  *destination = 2*word(entry+2);
  return length;
}

static bool load_sprite_set(FieldSpriteArt *art, const uint8_t *rom, unsigned set) {
  if(set >= FIELD_ART_SETS) return false;
  unsigned list = word(rom+0x10302+2*set);
  if(list < 0x8332 || list >= 0x83c4) return false;
  uint8_t unpacked[0x11a0];
  for(; list < 0x83c4; list++) {
    unsigned id = rom[0x8000+list];
    if(id == 255) return true;
    unsigned destination;
    size_t length = sprite_block(rom, id, unpacked, sizeof unpacked, &destination);
    if(!length) return false;
    size_t start = 0, count = length;
    /* The final five records reuse a subrange of a larger sprite sheet. */
    if(id >= 38) {
      const uint8_t *slice = rom+0x10470+4*(id-38);
      count = word(slice);
      start = word(slice+2);
    }
    if(!count || start+count > length || destination+count > sizeof art->tiles) return false;
    memcpy(art->tiles+destination, unpacked+start, count);
  }
  return false;
}

/* Each screen character occupies one half of two consecutive tile rows.
 * The source half is selected per character, independently of the slot. */
bool load_screen_tiles(uint8_t tiles[FIELD_SPRITE_BYTES], const uint8_t *rom,
                       StoryCommand cue, unsigned step) {
  if(!tiles || !rom) return false;
  unsigned id, dest;
  if(cue.op == STORY_SEPARATE_PAIR && step < 2) {
    id = step;
    dest = 0x2000+step*256;
  } else if(cue.op == STORY_REPLACE_SCREEN_LEADER && !step) {
    id = 0;
    dest = 0x2400;
  } else if(cue.op == STORY_SHOW_SCREEN_ACTOR && !step && cue.target < 2) {
    id = cue.value;
    dest = 0x2000+cue.target*256;
  } else return false;
  if(id >= 16) return false;
  unsigned address = lorom_pointer(rom+0x123b4+3*id);
  const uint8_t *block = lorom_span(rom, address, 2);
  uint8_t data[1024];
  if(!block || unpack_graphics(block, 65536-(address & 65535), data, sizeof data) != sizeof data ||
     !interleave_tiles(data, sizeof data)) return false;
  unsigned start = rom[0x1257c+id/8] & (1u << (id%8)) ? 256 : 0;
  for(unsigned row = 0; row < 2; row++)
    memcpy(tiles+dest+512*row, data+start+512*row, 256);
  return true;
}

bool load_field_palettes(Palette out[ACTOR_SLOTS], const uint8_t *rom, FieldAppearance look) {
  if(!out || !rom || look.playerArt >= FIELD_ART_SETS || look.fieldArt >= FIELD_ART_SETS)
    return false;
  Palette palettes[ACTOR_SLOTS];
  for(unsigned i = 0; i < ACTOR_SLOTS; i++) {
    unsigned set = i < 4 ? look.fieldArt : look.playerArt;
    unsigned address = lorom_pointer(rom+0x37945+3*set);
    const uint8_t *colors = lorom_span(rom, address, 32*(i+1));
    if(!colors) return false;
    for(unsigned j = 0; j < PALETTE_COLORS; j++)
      palettes[i].colors[j] = word(colors+32*i+2*j);
  }
  for(unsigned i = 0; i < ACTOR_SLOTS; i++) out[i] = palettes[i];
  return true;
}

bool load_field_sprites(FieldSpriteArt *out, const uint8_t *rom, FieldAppearance look) {
  if(!out || !rom) return false;
  FieldSpriteArt art = *out;
  if(!load_sprite_set(&art, rom, look.playerArt) || !load_sprite_set(&art, rom, look.fieldArt))
    return false;
  if(!load_field_palettes(art.palettes, rom, look)) return false;
  *out = art;
  return true;
}

bool load_story_art(StoryArt *art, StoryCommand cue, const uint8_t *rom, size_t size,
                    uint8_t *tiles, size_t capacity) {
  if(!art || !tiles || cue.detail > FADE_IN) return false;
  if(cue.op == STORY_SCREEN_EFFECT) {
    if(capacity < 2048) return false;
    *art = (StoryArt){.source=tiles,.length=2048,.destination=0x820,.direction=cue.detail};
    return true;
  }
  if(!rom || size != 0x100000 || cue.op != STORY_ACTOR_ART || cue.value > 34) return false;
  unsigned dest;
  size_t length = sprite_block(rom, cue.value, tiles, capacity, &dest);
  if(!length || dest+length > 65536) return false;
  *art = (StoryArt){.source=tiles,.length=length,.destination=dest,.direction=cue.detail};
  return true;
}

bool load_chase_art(ChaseArt *art, const uint8_t *rom, size_t size) {
  if(!art || !rom || size != 0x100000) return false;
  /* The last two bands extend into the bytes following the pattern table. */
  memcpy(art->patterns, rom+0x4259, sizeof art->patterns);
  for(unsigned i = 0; i < 128; i++)
    art->bob[i] = i < 64 ? rom[0x201fe + 2*i] >> 6 : 0;
  for(unsigned y = 0; y < 6; y++)
    for(unsigned x = 0; x < 14; x++)
      art->panel[y][x] = word(rom+0x4413+2*(14*y+x));
  const unsigned poses[] = {0xc53b,0xc4bb,0xc4f9,
    word(rom+0x7a73),word(rom+0x7a75),word(rom+0x7a77)};
  for(unsigned i = 0; i < CHASE_POSES; i++) {
    art->counts[i] = load_pose(rom, poses[i], art->parts[i], 16, &art->large[i]);
    if(!art->counts[i]) return false;
  }
  return true;
}

bool load_player_poses(ActorPose poses[PLAYER_POSES], SpritePart parts[PLAYER_POSES][WORLD_PART_LIMIT], const uint8_t *rom,
                        unsigned kind) {
  if(kind >= 23) return false;
  const uint8_t *bank = rom+0x10000;
  unsigned table = word(bank+2*kind);
  if(table < 0x8000 || table > 65536-2*PLAYER_POSES) return false;
  for(unsigned i = 0; i < PLAYER_POSES; i++) {
    unsigned address = word(bank+(table-0x8000)+2*i);
    poses[i].parts = parts[i];
    poses[i].count = load_pose(bank, address, parts[i], WORLD_PART_LIMIT, &poses[i].large);
    if(!poses[i].count) return false;
  }
  return true;
}
