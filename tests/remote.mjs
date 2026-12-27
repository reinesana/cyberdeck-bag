import { readFileSync } from 'node:fs';
import { runInNewContext } from 'node:vm';
import assert from 'node:assert/strict';
import { setImmediate as settle } from 'node:timers/promises';

const page = readFileSync(new URL('../Cyberdeck/Remote.h', import.meta.url), 'utf8');
const controls = {};
const calls = [];
let poll, keyboard, response = 'c 0 0 0\nBag: HELLO';
const document = {
  getElementById: id => controls[id] ??= {
    blur() {}, setAttribute() {}, classList: {toggle() {}},
    files: [], play() { this.paused = false; return Promise.resolve(); },
    pause() { this.paused = true; }
  },
  querySelectorAll: () => [],
  addEventListener: (_, callback) => keyboard = callback,
  createElement: () => ({
    getContext: () => ({drawImage() {}}),
    toBlob: done => done(new Blob(['JPEG']))
  })
};
runInNewContext(page.split('<script>')[1].split('</script>')[0], {
  document, Blob, setTimeout: fn => poll = fn,
  URL: {createObjectURL: file => file.name, revokeObjectURL() {}},
  fetch: async (path, opts) => {
    assert.equal(path, '/sync');
    assert.equal(opts.headers['X-Cyberdeck'], '1');
    calls.push(opts.body);
    return {ok: true, text: async () => response};
  }
});
await settle();
assert.equal(controls.history.textContent, 'Bag: HELLO');
document.getElementById('msg').value = 'HI';
await controls.chat.onsubmit({preventDefault() {}});
assert.equal(calls.at(-1), 'CHI');
controls.bridge.onclick();
for (const key of ['2', '2', 'Enter']) keyboard({key, target:{matches:()=>false}, preventDefault() {}});
await settle();
assert.deepEqual(calls.slice(-3), ['K2','K2','KE']);
controls.songs.files = [{name:'Alpha.mp3'}, {name:'Beta.wav'}];
controls.songs.onchange();
response = 'm 1 0 0';
await poll();
assert.equal(calls.at(-1), 'M1 0 Alpha');
assert.equal(controls.player.src, 'Beta.wav');
response = 'f 1 1 0';
await poll();
assert(controls.player.paused);
controls.clips.files = [{name:'one.mp4'}, {name:'two.mp4'}];
controls.clips.onchange();
Object.assign(controls.video, {readyState: 3, videoWidth:720, videoHeight:1280});
response = 'f 1 1 1';
await poll();
assert.equal(await calls.at(-1).text(), 'VJPEG');
assert.equal(controls.video.src, 'two.mp4');
