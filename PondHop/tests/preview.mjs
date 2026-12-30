import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

const html = readFileSync('preview/PondHop.html','utf8');
const wasm = Buffer.from(html.match(/atob\('([^']+)'\)/)[1],'base64');
const game = new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
const track = readFileSync('gccout/demo.pcm');
game.boot(0,3);
for(const expected of [0,1,2,3]){
    game.frame(25,1,1,296,89);
    assert.equal(game.level(),expected);
    assert.equal(game.samples(),expected ? 960 : 0);
    game.frame(25,1,0,180,180);
    game.frame(25,0,0,180,180);
    assert.equal(game.level(),expected);
}
game.boot(0,3);
let eventCount = 0;
for (let i = 0; i <= 88; i++) {
    const addr = game.frame(25, i >= 46 && i < 72, i === 46);
    const n = game.samples();
    if (n) {
        const pcm = Buffer.from(game.memory.buffer,game.pcm(),n*2);
        assert.ok(pcm.equals(track.subarray(i*800,i*800+n*2)));
        ++eventCount;
    }
    const snap = {27:'title',71:'charge',79:'air'}[i];
    if (!snap) continue;
    const ref = readFileSync('gccout/'+snap+'.ppm').subarray(-360*360*3);
    const pix = new Uint16Array(game.memory.buffer,addr,360*360);
    for (let j=0; j<pix.length; ++j) {
        if ((j%360-180)**2+(Math.floor(j/360)-180)**2>=180**2) continue;
        const c=pix[j];
        assert.equal(ref[3*j],Math.floor((c>>11)*255/31));
        assert.equal(ref[3*j+1],Math.floor(((c>>5)&63)*255/63));
        assert.equal(ref[3*j+2],Math.floor((c&31)*255/31));
    }
}
assert.equal(eventCount,6);
assert.equal(game.best(),2);
console.log('PASS: browser and native game match on title, charge, jump, audio and score.');
