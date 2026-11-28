// Optional real-browser verification. No desktop control, HTTP content server or npm browser runtime.
import fs from 'node:fs/promises';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {spawn} from 'node:child_process';
import assert from 'node:assert/strict';

const workspace=path.resolve(import.meta.dirname,'..'),root=path.dirname(workspace);
const destination=path.join(workspace,'.cache/browser-check');
await fs.mkdir(destination,{recursive:true});
const browser=process.env.CYDOC_BROWSER || 'C:/Program Files/Google/Chrome/Application/chrome.exe';
const chrome=spawn(browser,['--headless=new','--remote-debugging-port=0','--remote-debugging-address=127.0.0.1',
  '--user-data-dir='+path.join(destination,'profile'),'--no-first-run','--no-default-browser-check',
  '--disable-background-networking','--disable-component-update','--disable-default-apps','--disable-extensions',
  '--disable-sync','--metrics-recording-only','about:blank'],{windowsHide:true,stdio:['ignore','ignore','pipe']});
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
let stderr='',socket,serial=0,session;
const waiting=new Map(),errors=[],requests=[],failed=[];
chrome.stderr.on('data',data=>{stderr+=data;});
chrome.on('error',error=>{stderr+=error.message;});
async function until(fn,label){
  const deadline=Date.now()+25000;
  while(Date.now()<deadline){if(await fn())return;await pause(100);}
  throw Error('Timed out: '+label+'\n'+stderr.slice(-800));
}
function send(method,params={},target=session){
  const id=++serial;
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>{waiting.delete(id);reject(Error('CDP timeout: '+method));},15000);
    waiting.set(id,{resolve:value=>{clearTimeout(timer);resolve(value);},reject:error=>{clearTimeout(timer);reject(error);}});
    socket.send(JSON.stringify({id,method,params,...(target?{sessionId:target}:{})}));
  });
}
async function evaluate(expression){
  const result=await send('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});
  if(result.exceptionDetails)throw Error(JSON.stringify(result.exceptionDetails));
  return result.result.value;
}
const selector=css=>'document.querySelector('+JSON.stringify(css)+')';
async function ready(css){await until(()=>evaluate('Boolean('+selector(css)+')'),'selector '+css);}
async function click(css){await ready(css);await evaluate(selector(css)+'.click()');}
const base=pathToFileURL(path.join(root,'Documentation/Documentation.html')).href;
async function navigate(route){
  await send('Page.navigate',{url:base+'#/'+route});
  const [locale,id]=route.split('/');
  await until(()=>evaluate(`document.documentElement.lang===${JSON.stringify(locale)} && Boolean(document.querySelector('.article-title h1')) && location.hash.startsWith(${JSON.stringify('#/'+locale+'/'+id)}) && document.querySelector('.article-title h1').textContent===${JSON.stringify(manifest.pages.find(page=>page.id===id&&page.locale===locale).title)}`),'page '+route);
}
async function screenshot(name){
  await evaluate('new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))');
  const {data}=await send('Page.captureScreenshot',{format:'png',captureBeyondViewport:false});
  await fs.writeFile(path.join(destination,name+'.png'),Buffer.from(data,'base64'));
}
const manifest=JSON.parse(await fs.readFile(path.join(root,'Documentation/DocData/manifest.json'),'utf8'));
try{
  await until(()=>/DevTools listening on (ws:\/\/[^\s]+)/.test(stderr),'headless browser startup');
  socket=new WebSocket(stderr.match(/DevTools listening on (ws:\/\/[^\s]+)/)[1]);
  await new Promise((resolve,reject)=>{socket.onopen=resolve;socket.onerror=reject;});
  socket.onmessage=event=>{
    const message=JSON.parse(event.data);
    if(message.id){const item=waiting.get(message.id);if(item){waiting.delete(message.id);message.error?item.reject(Error(JSON.stringify(message.error))):item.resolve(message.result);}return;}
    if(message.method==='Runtime.exceptionThrown')errors.push(message.params.exceptionDetails);
    if(message.method==='Network.requestWillBeSent')requests.push(message.params.request.url);
    if(message.method==='Network.loadingFailed')failed.push(message.params);
  };
  const {targetId}=await send('Target.createTarget',{url:'about:blank'},null);
  ({sessionId:session}=await send('Target.attachToTarget',{targetId,flatten:true},null));
  await send('Page.enable');await send('Runtime.enable');await send('Network.enable');
  await send('Emulation.setDeviceMetricsOverride',{width:1440,height:1000,deviceScaleFactor:1,mobile:false});
  // Force the document target offline as well as rejecting any network-dependent reader behavior.
  await send('Network.emulateNetworkConditions',{offline:true,latency:0,downloadThroughput:0,uploadThroughput:0});
  await navigate('en/getting-started');
  assert.equal(await evaluate('document.documentElement.scrollWidth<=innerWidth'),true);
  assert.equal(await evaluate("document.querySelectorAll('.steps .step-result, .step-result').length>0 || document.querySelector('article').textContent.includes('Expected result')"),true);
  await screenshot('getting-started-en-desktop');
  await evaluate("document.querySelector('[data-cydoc-id=\"interface-tour\"]').scrollIntoView({behavior:'instant',block:'center'})");
  await ready('.gallery-content .cy-image');
  await until(()=>evaluate("[...document.querySelectorAll('.gallery-content img')].every(img=>img.complete && img.naturalWidth>0)"),'gallery local images');
  // Follow the reader pagination rather than assigning its next route.
  await click('.pagination-next[href="#/en/navigation"]');
  await until(()=>evaluate("document.querySelector('.article-title h1')?.textContent==='Navigation and multiple windows'"),'next task');
  await navigate('en/git-workflow/create-a-revision');await ready('.diagram-expand');
  const originalSvg=await evaluate("document.querySelector('article .diagram svg').getAttribute('aria-describedby')");
  await click('.diagram-expand');assert.equal(await evaluate("document.querySelector('.diagram-dialog').open"),true);
  await send('Input.dispatchKeyEvent',{type:'keyDown',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
  await send('Input.dispatchKeyEvent',{type:'keyUp',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
  await until(()=>evaluate("!document.querySelector('.diagram-dialog').open"),'diagram escape');
  assert.equal(await evaluate("document.querySelector('article .diagram svg').getAttribute('aria-describedby')"),originalSvg);
  await evaluate("const locale=document.querySelector('.locale-control select');locale.value='fr';locale.dispatchEvent(new Event('change',{bubbles:true}))");
  await until(()=>evaluate("location.hash==='#/fr/git-workflow/create-a-revision' && document.documentElement.lang==='fr'"),'locale preserving anchor');
  await screenshot('git-tutorial-fr-desktop');
  await navigate('fr/git-graphs/merge-example');
  await evaluate("document.querySelector('[data-cydoc-id=\"commit-topology\"]').scrollIntoView({behavior:'instant',block:'center'})");
  await ready('.cy-graph .graph-node');
  await evaluate("document.querySelector('.cy-graph').scrollIntoView({behavior:'instant',block:'center'})");
  assert.equal(await evaluate("document.querySelector('.cy-graph').classList.contains('is-exploring')"),false);
  await click('[data-graph="explore"]');assert.equal(await evaluate("document.querySelector('.cy-graph').classList.contains('is-exploring')"),true);
  await send('Input.dispatchKeyEvent',{type:'keyDown',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
  await send('Input.dispatchKeyEvent',{type:'keyUp',key:'Escape',code:'Escape',windowsVirtualKeyCode:27});
  assert.equal(await evaluate("document.querySelector('.cy-graph').classList.contains('is-exploring')"),false);
  await click('.graph-text-view summary');await ready('[data-locate-node="M"]');
  await click('[data-locate-node="M"]');
  assert.equal(await evaluate("document.activeElement?.dataset.node"),'M');
  await screenshot('commit-graph-fr-desktop');
  await navigate('fr/troubleshooting/partial-lfs-files');
  await send('Input.dispatchKeyEvent',{type:'keyDown',key:'k',code:'KeyK',modifiers:2,windowsVirtualKeyCode:75});
  await send('Input.dispatchKeyEvent',{type:'keyUp',key:'k',code:'KeyK',windowsVirtualKeyCode:75});
  await until(()=>evaluate("document.querySelector('.search-dialog').open"),'Ctrl+K search');
  await evaluate("const search=document.querySelector('.search-dialog input');search.value='cyrevision-partial';search.dispatchEvent(new Event('input',{bubbles:true}))");
  await ready('.search-dialog .search-result');
  assert.equal(await evaluate("[...document.querySelectorAll('.search-dialog .search-result')].some(a=>a.getAttribute('href')?.includes('partial-lfs-files'))"),true);
  await screenshot('search-fr-desktop');
  await navigate('fr/getting-started/interface-tour');
  await evaluate("document.querySelector('[data-cydoc-id=\"interface-tour\"]').scrollIntoView({behavior:'instant',block:'center'})");
  await ready('.gallery-content .cy-image');
  await send('Emulation.setDeviceMetricsOverride',{width:390,height:844,deviceScaleFactor:1,mobile:true});
  await send('Emulation.setTouchEmulationEnabled',{enabled:true});
  await evaluate("document.querySelector('h1').scrollIntoView({behavior:'instant',block:'start'})");
  assert.equal(await evaluate('document.documentElement.scrollWidth<=innerWidth'),true);
  await screenshot('getting-started-fr-mobile');
  await evaluate("document.querySelector('.cy-gallery').scrollIntoView({behavior:'instant',block:'center'})");
  await screenshot('gallery-fr-mobile');
  assert.equal(errors.length,0,JSON.stringify(errors));
  assert.equal(requests.some(url=>/^https?:/.test(url)),false,JSON.stringify(requests));
  assert.equal(failed.filter(item=>!item.canceled).length,0,JSON.stringify(failed));
  const result={browser,transport:'file://',network:'offline',localResources:new Set(requests).size,pagesPerLocale:manifest.pages.length/2,
    checks:['task pagination','shared anchor locale switch','Ctrl+K section search','gallery image loading','diagram enlargement/Escape','graph exploration/Escape and text view','390px touch layout'],
    exceptions:errors,failedRequests:failed};
  await fs.writeFile(path.join(destination,'result.json'),JSON.stringify(result,null,2)+'\n');
  console.log(JSON.stringify(result,null,2));
}catch(error){
  await fs.writeFile(path.join(destination,'failure.json'),JSON.stringify({message:error.message,errors,requests,failed,dom:await evaluate('document.body.innerHTML').catch(()=>null)},null,2));
  if(socket?.readyState===WebSocket.OPEN)await screenshot('failure').catch(()=>{});
  throw error;
}finally{
  if(socket?.readyState===WebSocket.OPEN){await send('Browser.close',{},null).catch(()=>{});socket.close();}
  if(chrome.exitCode===null)chrome.kill();
}
