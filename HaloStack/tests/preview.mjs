import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';

const page = readFileSync('preview/HaloStack.html','utf8');
const wasm = Buffer.from(page.match(/atob\('([^']+)'\)/)[1],'base64');
const game = new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
game.boot(0);
let ptr;
for (let i=0;i<=72;++i) {
    ptr=game.frame(25,i===54?1:0);
    if(i!==21 && i!==72) continue;
    const name=i===21?'title':'start';
    const ppm=readFileSync('gccout/'+name+'.ppm').subarray(-360*360*3);
    const pix=new Uint16Array(game.memory.buffer,ptr,360*360);
    for(let p=0;p<pix.length;p++){
        if((p%360-180)**2+(Math.floor(p/360)-180)**2>=180**2)continue;
        const c=pix[p];
        assert.equal(ppm[3*p],Math.floor((c>>11)*255/31));
        assert.equal(ppm[3*p+1],Math.floor(((c>>5)&63)*255/63));
        assert.equal(ppm[3*p+2],Math.floor((c&31)*255/31));
    }
}
for(let i=73;i<94;i++)game.frame(25,0);
game.frame(25,1);
assert.equal(game.best(),1);
console.log("PASS: the offline HTML uses identical title and gameplay pixels and accepts the first drop.");
