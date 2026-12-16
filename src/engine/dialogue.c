#include "dialogue.h"

static uint32_t prepare_reply(unsigned id, TalkContext context, uint32_t flags, TalkResult *out) {
  switch(id) {
    case 0: out->inserts[0] = 0x4019; break;
    case 1: out->showQuantity = true; break;
    case 2: out->inserts[0] = 0x5017; break;
    case 9: out->inserts[0] = 0x501a; break;
    case 15: case 26: case 30: out->requestService = true; break;
    case 17: case 18: case 19: case 20:
      if(!(context.presentPaths & (1u<<5)) && (flags & (UINT32_C(1)<<17))) flags |= UINT32_C(1)<<21;
      else flags &= ~(UINT32_C(1)<<21);
      out->inserts[0] = 0x4004;
      break;
    case 21:
      if(context.hasItem9) flags |= 1u<<13;
      out->inserts[0] = 0x4020;
      break;
    case 25: out->inserts[0] = 0x4004; break;
    case 31: out->inserts[0] = 0x401d; break;
    case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 40:
      out->inserts[0] = 0x4012;
      break;
    case 41: out->event = 0x41; break;
    case 56:
      if(context.leaderHp < 14) flags |= 4;
      else flags &= ~UINT32_C(4);
      break;
    case 60: case 61:
      out->inserts[0] = context.presentPaths & (1u<<11) ? 0x8061 : 0x8052;
      out->inserts[1] = context.presentPaths & (1u<<12) ? 0x8054 : 0x8052;
      break;
    case 92:
      out->clearColor = true;
      out->event = 0x37;
      break;
  }
  return flags;
}

bool talk_to_character(TalkResult *out, const DialogueBook *book, const InteractionQuery *query,
                       const WorldObject walkers[WALKER_SLOTS], bool acrossCounter,
                       TalkContext context, uint8_t flags[4]) {
  unsigned slot = find_speaker(query, walkers, acrossCounter);
  TalkResult result = {.slot=slot, .script=NO_DIALOGUE};
  if(slot == WALKER_SLOTS) {
    result.script = 49;
  } else {
    unsigned id = walkers[slot].id;
    if(id == 103 || id == 108) {
      result.event = id == 103 ? 0x43 : 0x4c;
    } else {
      if(id >= DIALOGUE_SPEAKERS) return false;
      const Conversation *conversation = &book->speakers[id];
      if(conversation->count > MAX_REPLIES) return false;
      uint32_t story = 0;
      for(unsigned i = 0; i < 4; i++) story |= (uint32_t)flags[i] << (8*i);
      story = prepare_reply(id, context, story, &result);
      unsigned index = 0;
      while(index < conversation->count) {
        const Reply *reply = &conversation->replies[index];
        if((story & reply->required) == reply->required && !(story & reply->forbidden)) {
          result.script = reply->script;
          story |= reply->setFlags;
          break;
        }
        index++;
      }
      if(index == conversation->count) return false;
      for(unsigned i = 0; i < 4; i++) flags[i] = story >> (8*i);
    }
  }
  *out = result;
  return true;
}

SupportResult give_support_card(SupportInventory *inventory, const uint8_t attributes[SUPPORT_TYPES],
                                unsigned type, unsigned scene) {
  if(type >= SUPPORT_TYPES || inventory->count > SUPPORT_CAPACITY) return INVALID_SUPPORT_CARD;
  if(inventory->count == SUPPORT_CAPACITY) return SUPPORT_FULL;
  uint8_t traits = type == 26 && scene == 5 ? 0x84 : attributes[type];
  inventory->cards[inventory->count++] = (SupportCard){type, traits};
  return SUPPORT_ADDED;
}

bool discard_support_card(SupportInventory *inventory, unsigned slot) {
  if(!inventory || inventory->count > SUPPORT_CAPACITY || slot >= inventory->count) return false;
  for(unsigned i = slot + 1; i < inventory->count; i++)
    inventory->cards[i-1] = inventory->cards[i];
  inventory->cards[--inventory->count] = (SupportCard){0};
  return true;
}

static void heal_party(Hero heroes[ALLY_SLOTS]) {
  for(unsigned i = 0; i < ALLY_SLOTS; i++) {
    Hero *hero = &heroes[i];
    if(!hero->active || !hero->hp) continue;
    hero->hp = hero->maxHp;
    hero->ki = hero->maxKi;
  }
}

ActionResult apply_dialogue_action(DialogueState *state, unsigned script, unsigned action,
                                   const uint8_t attributes[SUPPORT_TYPES]) {
  const ActionResult invalid = {ACTION_INVALID,0};
  SupportInventory *inventory = state->inventory;
  switch(action) {
    case GIVE_SUPPORT_CARD:
      if(!inventory || !attributes) return invalid;
      switch(give_support_card(inventory, attributes, state->offer & 255, state->scene)) {
        case SUPPORT_ADDED: return (ActionResult){ACTION_CLOSE,0};
        case SUPPORT_FULL: return (ActionResult){ACTION_REPLACE_CARD,0};
        default: return invalid;
      }
    case HEAL_WITH_FADE: case HEAL_WITH_FLASH:
      if(!state->heroes) return invalid;
      heal_party(state->heroes);
      return (ActionResult){action == HEAL_WITH_FADE ? ACTION_HEAL_FADE : ACTION_HEAL_FLASH,0};
    case START_EVENT_5: return (ActionResult){ACTION_EVENT,5};
    case START_SCRIPT_EVENT:
      if(script < 108 || script > 111) return invalid;
      return (ActionResult){ACTION_EVENT,script-102};
    case HIDE_COMPANIONS: return (ActionResult){ACTION_HIDE_COMPANIONS,0};
    case START_EVENT_4: return (ActionResult){ACTION_EVENT,4};
    case PAY_REWARD: {
      uint16_t total = state->balance + state->reward;
      state->balance = total > 999 ? 999 : total;
      return (ActionResult){ACTION_CLOSE,0};
    }
    case TRADE_CARD_9: case TRADE_CARD_32: {
      if(!inventory || inventory->count > SUPPORT_CAPACITY) return invalid;
      unsigned type = action == TRADE_CARD_9 ? 9 : 32;
      for(unsigned i = 0; i < inventory->count; i++) {
        if(inventory->cards[i].type == type) {
          discard_support_card(inventory, i);
          break;
        }
      }
      return (ActionResult){ACTION_CONTINUE,0};
    }
    case START_EVENT_20: return (ActionResult){ACTION_EVENT,20};
    case START_EVENT_21: return (ActionResult){ACTION_EVENT,21};
    case START_EVENT_60: return (ActionResult){ACTION_EVENT,60};
    case START_EVENT_70: return (ActionResult){ACTION_EVENT,70};
    case CONSUME_SELECTED_CARD:
      if(!state->flags || !discard_support_card(inventory, state->selectedCard)) return invalid;
      state->flags[1] |= 1u << 6;
      return (ActionResult){ACTION_CONTINUE,0};
    case END_FLIGHT: return (ActionResult){ACTION_LAND,0};
    default: return (ActionResult){ACTION_UNHANDLED,0};
  }
}
