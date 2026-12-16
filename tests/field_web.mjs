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

assert.ok(api.field_start());
frame('98b76bbdb01d5a85fe382c3cf0f951342e721b9c0cb6a39b2dac93404744b629');
for(let i = 0; i < 32; i++) step(i < 4 ? 2 : 8);
step(1, 16);
assert.equal(api.field_location(), 16);
frame('a77471f8f0d22912363f97d5d76681c2f99156d3374fc3e04b4c8ad4cff5f699');
for(let i = 0; i < 41; i++) step(i < 9 ? 4 : 1);
step(0, 16);
frame('9311b5aeb5b87e3d6294960cc570c839df7bfbe5e29bb129c2e35ca5d474e3fd');
for(let i = 0; i < 6; i++) step(0, 16);
step(0, 32);
assert.equal(api.field_location(), 0);
assert.ok(api.field_start());
for(let i = 0; i <= 120; i++) step(i > 72 ? 4 : 0, i ? 0 : 128);
frame('99dc3d005db208b5448bd131d1f7cd8a211e4cf5db66b797df9dd3f62d8b4de4');
assert.ok(api.field_start());
for(let i = 0; i < 194; i++) step(i > 72 ? 1 : 0, i ? 0 : 128);
assert.equal(api.field_location(), 1);
for(let i = 0; i < 25 && api.field_location() === 1; i++) {
  assert.ok(api.field_draw());
  step(0, 16);
}
assert.equal(api.field_location(), 0);
console.log('Verified four native frame hashes, house dialogue and battle return.');
