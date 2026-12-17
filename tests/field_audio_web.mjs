// Exercise the packaged page's scheduler with a deterministic Web Audio clock.
import {readFileSync} from 'node:fs';
import {webcrypto} from 'node:crypto';
import {runInNewContext} from 'node:vm';
import assert from 'node:assert/strict';

const script = readFileSync(process.argv[2],'utf8').split('<script>')[1].split('</script>')[0];
const elements = {}, listeners = {}, sources = [];
let now = 0, frame;
class AudioContext {
  get currentTime() { return now; }
  createBuffer(channels,length,rate) {
    assert.equal(channels,2);
    assert.equal(rate,32000);
    const data = [new Float32Array(length),new Float32Array(length)];
    return {length,getChannelData: index=>data[index]};
  }
  createBufferSource() {
    return {
      connect() {},
      start(time) { this.time = time; sources.push(this); },
      stop() { this.stopped = true; }
    };
  }
}

runInNewContext(script,{
  crypto:webcrypto, WebAssembly, atob, AudioContext, ImageData:class {}, console,
  confirm:()=>true, requestAnimationFrame:fn=>frame=fn,
  addEventListener:(key,fn)=>listeners[key]=fn,
  document:{
    querySelector:()=>({getContext:()=>({putImageData(){}})}),
    querySelectorAll:()=>[], getElementById:id=>elements[id]??={}
  }
});
for(let i=0;i<200 && !frame;i++) await new Promise(r=>setTimeout(r,10));
assert.ok(frame);
function tick(count) {
  for(let i=0;i<count;i++) {
    now += 0.01667;
    frame(now*1000);
    for(const source of sources)
      if(source.time+source.buffer.length/32000 <= now) source.onended();
  }
}
tick(2);
assert.equal(sources.length,0);
elements.sound.onclick();
tick(60);
assert.equal(sources.length,60);
let start = sources[0].time;
let total = 0;
for(const source of sources) {
  assert.ok(Math.abs(source.time-start-total/32000)<1e-9);
  assert.ok(!source.stopped);
  total += source.buffer.length;
}
assert.equal(total,32000);
assert.ok(sources.some(({buffer})=>buffer.getChannelData(0).some(
  (value,i)=>value!==buffer.getChannelData(1)[i])));
elements.sound.onclick();
assert.ok(sources.at(-1).stopped);
tick(5);
assert.equal(sources.length,60);
elements.sound.onclick();
tick(2);
assert.equal(sources.length,62);
listeners.blur();
assert.ok(sources.at(-1).stopped);
tick(5);
assert.equal(sources.length,62);
elements.pause.onclick();
tick(3);
assert.ok(!sources.at(-1).stopped);
elements.restart.onclick();
assert.ok(sources.at(-1).stopped);
console.log('Verified stereo scheduling, mute, pause and restart.');
