// Node-based DOM stub: tests actual Connect parser and command routing, not Web Serial/audio.
const fs=require('node:fs'), path=require('node:path'), vm=require('node:vm'), assert=require('node:assert/strict');
const html=fs.readFileSync(path.join(__dirname,'../connect/index.html'),'utf8');
const elements=new Map([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],{value:'',textContent:'',disabled:false,checked:true,options:[],addEventListener(){},replaceChildren(...a){this.options=a;this.value=a[0]?.value??''},add(o){this.options.push(o);if(this.options.length===1)this.value=o.value}}]));
const commands=[];const context=vm.createContext({document:{getElementById(id){assert(elements.has(id),'Unknown DOM id '+id);return elements.get(id)}},navigator:{serial:{}},localStorage:{getItem(){return null},setItem(){}},Option:class{constructor(text,value){this.text=text;this.value=value}},TextEncoder,Date,console,setTimeout(){return 1},clearTimeout(){},setInterval(){},commands});
vm.runInContext(html.match(/<script>([\s\S]*?)<\/script>/)[1],context);
const run=s=>vm.runInContext(s,context), el=id=>elements.get(id);
run("writer={write:async b=>commands.push(new TextDecoder().decode(b))}"); // TextDecoder supplied below before use
context.TextDecoder=TextDecoder;
run("controls(true); discoverAcademy()");assert.equal(commands.at(-1),'practice list\n');
run("line('[ACADEMY] EXERCISE char_tx|Character sending');line('[ACADEMY] LIST_END');line('[ACADEMY] STATE idle _ 0 0 0 0 0 0 0 _')");
assert.equal(el('acadexercise').value,'char_tx');assert.equal(el('acadstart').disabled,false);
run("$('acadstart').onclick()");assert.equal(commands.at(-1),'practice start char_tx\n');
run("line('[ACADEMY] STATE active char_tx 0 10 0 75 0 0 0 _')");assert.equal(el('acadprompt').textContent,'K');assert.equal(el('acadcode').textContent,'');assert.equal(el('apply').disabled,true);
run("$('acadhint').onclick()");assert.equal(commands.at(-1),'practice hint\n');
run("line('[ACADEMY] STATE active char_tx 0 10 0 75 0 0 1 -.-')");assert.equal(el('acadcode').textContent,'-.-');
run("line('[ACADEMY] STATE active char_tx 1 10 0 77 75 69 1 --')");assert.equal(el('acadprompt').textContent,'M');assert.equal(el('acadfeedback').textContent,'Last: sent E · expected K · Incorrect');assert.equal(el('acadscore').textContent,'0 correct · 0% accuracy');
run("line('[ACADEMY] STATE complete char_tx 10 10 9 0 77 77 1 _')");assert.equal(el('acadprompt').textContent,'9/10');assert.equal(el('acadscore').textContent,'9 correct · 90% accuracy');assert.equal(el('acadstop').disabled,false);assert.equal(el('acadstart').disabled,true);
run("$('acadstop').onclick()");assert.equal(commands.at(-1),'practice stop\n');
run("line('[ACADEMY] STATE idle _ 0 0 0 0 0 0 0 _');line('[SYSINFO] 4194304 631840 1310720 361492 267108 266868 110580 0 0 627000')");assert.equal(el('apply').disabled,false);assert.match(el('sysdata').textContent,/73\.9%/);assert.match(el('sysdata').textContent,/627 s/);
run("line('[ACADEMY] EXERCISE char_rx|Character receiving');$('acadexercise').value='char_rx';$('acadstart').onclick()");assert.equal(commands.at(-1),'practice start char_rx\n');
run("line('[ACADEMY] STATE active char_rx 0 10 0 0 0 0 0 _');line('[ACADEMY] PLAY 44100 7938 2646 2646 2646 7938')");assert.equal(el('acadprompt').textContent,'?');assert.equal(el('acadsubmit').disabled,true);
run("line('[ACADEMY] RXREADY 1');$('acadanswer').value='k';$('acadsubmit').onclick()");assert.equal(commands.at(-1),'practice answer 1 K\n');
run("line('[ACADEMY] STATE active char_rx 1 10 1 0 75 75 0 _');line('[ACADEMY] RXREADY 1');$('acadrepeat').onclick()");assert.equal(commands.at(-1),'practice repeat\n');
run("line('[ACADEMY] AUDIO_STOP');line('[ACADEMY] STATE idle _ 0 0 0 0 0 0 0 _')");assert.equal(el('acadsubmit').disabled,true);
run('closing=true;resetAcademy()');assert.equal(el('acadstart').disabled,true);assert.equal(el('acadprompt').textContent,'—');
console.log('PASS: Connect discovery, start, prompt, hint, incorrect feedback, result, stop, existing memory parser, disconnect reset');
