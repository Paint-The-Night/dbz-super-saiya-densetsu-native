// Run with Node on the packaged offline file. No browser or ROM required.
import {readFileSync} from 'node:fs';
import {createHash, randomFillSync} from 'node:crypto';
import assert from 'node:assert/strict';

const html = readFileSync(process.argv[2], 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
new Function(script); // Parse without executing the browser UI.
const bytes = Buffer.from(script.match(/atob\('([A-Za-z0-9+/=]+)'\)/)[1], 'base64');
const {instance} = await WebAssembly.instantiate(bytes, {wasi_snapshot_preview1: {
  random_get(ptr, size) {
    randomFillSync(new Uint8Array(api.memory.buffer, ptr, size));
    return 0;
  }
}});
const api = instance.exports;
api._initialize();

function frame(expected) {
  const ptr = api.field_draw();
  assert.ok(ptr);
  const rgba = new Uint8Array(api.memory.buffer, ptr, 256*240*4);
  const rgb = rgba.filter((_, i) => i%4 !== 3);
  assert.equal(createHash('sha256').update(rgb).digest('hex'), expected);
}
function step(direction = 0, pressed = 0) {
  assert.ok(api.field_step(direction, pressed, 0));
}

assert.ok(api.field_title());
assert.equal(api.field_location(), 206);
let samples = 0, stereo = false;
for(let i = 0; i < 560; i++) {
  step();
  if(i >= 60) continue;
  const addr = api.field_audio();
  assert.ok(addr);
  const count = api.field_audio_frames();
  const pcm = new Int16Array(api.memory.buffer,addr,count*2);
  samples += count;
  stereo ||= pcm.some((v,j)=>!(j%2) && v !== pcm[j+1]);
}
assert.equal(samples,32000);
assert.ok(stereo);
frame('907288f41e9ac72c6e48d7e32dc1ecb8c115939f65a888bca94f9e2f6645bd88');
step(0, 16);
assert.equal(api.field_location(), 204);
assert.equal(api.field_save(0), 0);
for(let i = 0; i < 1785; i++) step();
assert.equal(api.field_location(), 207);
assert.equal(api.field_save(0), 0);
frame('f929b04d4cfa034c0a9d4f2741eac9eefcce5fc8eab37c0e393a82486baba233');
step(0, 16);
assert.equal(api.field_location(), 204);
for(let i = 0; i < 164; i++) step();
frame('12e545acfee4cd9f7cdf5d3c7231dbea876d7a88ba6065915fbe7ba901de7023');
step(0, 16);
assert.equal(api.field_location(), 205);
const cue = api.field_audio();
assert.ok(cue);
assert.ok([533,534].includes(api.field_audio_frames()));
assert.ok(new Int16Array(api.memory.buffer,cue,2*api.field_audio_frames()).some(v=>v));
assert.equal(api.field_audio(),0);
for(let i = 0; i < 170; i++) step();
frame('875224dbb168882bf79f888edd5cc8f3b1bb744a2cbf24cc2540b1a5bb95b089');
step(0, 32);
assert.equal(api.field_location(), 0);
frame('98b76bbdb01d5a85fe382c3cf0f951342e721b9c0cb6a39b2dac93404744b629');
for(let i = 0; i < 32; i++) step(i < 4 ? 2 : 8);
step(1, 16);
assert.equal(api.field_location(), 16);
assert.equal(api.field_save(0), 0);
frame('a77471f8f0d22912363f97d5d76681c2f99156d3374fc3e04b4c8ad4cff5f699');
for(let i = 0; i < 41; i++) step(i < 9 ? 4 : 1);
step(0, 16);
frame('9311b5aeb5b87e3d6294960cc570c839df7bfbe5e29bb129c2e35ca5d474e3fd');
for(let i = 0; i < 6; i++) step(0, 16);
step(0, 32);
assert.equal(api.field_location(), 0);
assert.ok(api.field_start());
for(let i = 0; i <= 120; i++) step(i > 72 ? 4 : 0, i ? 0 : 128);
frame('735c11a315ed64d4285f0a58f5d01afa8fcffd08fbf4350ddf394cc92b34fcf4');
assert.ok(api.field_start());
for(let i = 0; i < 194; i++) step(i >= 72 ? 1 : 0, i ? 0 : 128);
assert.equal(api.field_location(), 1);
for(let i = 0; i < 25 && api.field_location() === 1; i++) {
  assert.ok(api.field_draw());
  step(0, 16);
}
assert.equal(api.field_location(), 0);
// The field shortcut freezes movement while the two status pages are open.
assert.ok(api.field_start());
step(0,256);
assert.equal(api.field_save(0),0);
assert.ok(api.field_draw());
step(0,16);
step(2);
assert.ok(api.field_draw());
step(0,32);
assert.equal(api.field_save(0),0);
step(0,32);
assert.ok(api.field_save(0));
// Menu, Up, submenu, Up, Save, Yes, third slot. The host persists it.
step(0,2048);
assert.equal(api.field_save(0),0);
for(const key of [1,16,1,16,16,1]){
  step(0,key);
  assert.ok(api.field_draw());
}
assert.equal(api.field_step(0,16,0),4);
assert.equal(api.field_slot(2),0);
api.field_save_finished(0);
assert.ok(api.field_draw());
assert.equal(api.field_step(0,16,0),4);
assert.ok(api.field_save(2));
api.field_save_finished(1);
assert.ok(api.field_draw());
assert.equal(api.field_step(0,16,0),1);
assert.equal(api.field_slot(2),1);
assert.equal(api.field_step(0,0,0),1);
// Reopen the same file after restarting the player. Corrupt each copy
// separately to exercise fallback and rejection without losing the game.
assert.ok(api.field_start());
assert.ok(api.field_save(0));
const storage = new Uint8Array(api.memory.buffer,api.field_battery(),8192);
assert.equal(api.field_slot(0),1);
assert.equal(api.field_slot(1),0);
for(let i = 0; i <= 120; i++) step(i > 72 ? 4 : 0, i ? 0 : 128);
assert.ok(api.field_save(1));
const saved = storage.slice();
storage.fill(0);
assert.ok(api.field_title());
assert.equal(api.field_load(0),0);
storage.set(saved);
step();
assert.ok(api.field_load(1));
assert.equal(api.field_audio(),0);
frame('735c11a315ed64d4285f0a58f5d01afa8fcffd08fbf4350ddf394cc92b34fcf4');
assert.ok(api.field_title());
step(0,16);
step(0,16); // With saved games, wait for the title credits to settle.
assert.equal(api.field_location(),204);
for(let i=0;i<145;i++)step();
step(0,16);
assert.equal(api.field_location(),211);
for(let i=0;i<15;i++)step(0,16);
assert.equal(api.field_location(),211);
step(0,16);
assert.equal(api.field_location(),205); // Game Start is the default.
assert.ok(api.field_title());
step(0,16);
for(let i=0;i<186;i++)step();
step(0,16);
for(let i=0;i<20;i++)step();
assert.ok(api.field_draw());
step(8);
step(8);
step(0,16);
assert.equal(api.field_location(),208);
assert.equal(api.field_selection(),0);
for(let i=0;i<56;i++)step();
assert.ok(api.field_draw());
step(2);
assert.equal(api.field_selection(),1);
step(0,16);
assert.equal(api.field_location(),210);
for(let i=0;i<154;i++)step(0,16);
assert.equal(api.field_location(),209);
assert.ok(api.field_draw());
step(0,32);
assert.equal(api.field_location(),208);
step(0,16);
for(let i=0;i<154;i++)step();
step(0,16);
for(let i=0;i<129;i++)step();
const hover='0479bca82989bafd1f2d0996fa2a4667f32844b4d8d5991b1fdd23e3f0bb2472';
frame(hover);
assert.ok(api.field_save(2));
assert.ok(api.field_load(2));
frame(hover);
// Compare the flight command, lift, landing menu and touchdown with
// the Rev 1 frames used by test_title_rom.c. Slot one is on foot.
assert.ok(api.field_title());
step(0,16);
step(0,2048);
assert.equal(api.field_selection(),0);
step(0,16);
for(let i=0;i<154;i++)step();
step(0,16);
const flightFrames = new Map([
  [1260,'fd4f6b1f91cdfd86cbec572b1c559bef00012b153f67a0b8c489df6bed02653f'],
  [1306,'6f7090339c6e6c4f665b13e04c5dd1bc163b6e9dd6aefe345b8cb19a1b3e29f4'],
  [1398,'11efb7ffad31a0f6a393b75337ebfb36bd140b90d343ffc2b760181bbc0c371b'],
  [1450,'d6b9bf8006c863e7d6bc9cc852639016910c3e97e73659e7b7d4c793e85fc5e6'],
  [1480,'6a109a27f4f7f75a3d8896f88f5fd63a49d11840a9952c7f46ea0866ecd2af7f'],
]);
for(let tick=962;tick<=1480;tick++) {
  const menu = tick===1202 || tick===1372;
  const down = tick===1232 || tick===1252;
  const confirm = tick===1272 || tick===1402;
  step(down ? 2 : 0, menu ? 2048 : confirm ? 16 : 0);
  if(flightFrames.has(tick))frame(flightFrames.get(tick));
}
storage[0x100] ^= 1;
assert.equal(api.field_slot(0),2);
assert.ok(api.field_load(0));
storage[0x1100] ^= 1;
assert.equal(api.field_slot(0),3);
assert.equal(api.field_load(0),0);
frame('98b76bbdb01d5a85fe382c3cf0f951342e721b9c0cb6a39b2dac93404744b629');
console.log('Verified native frames, dialogue, battle return, save slots and backup recovery.');
