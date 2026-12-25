// SPDX-License-Identifier: MPL-2.0
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {createRequire} from 'node:module'
import {resolve} from 'node:path'
import {pathToFileURL} from 'node:url'
const studio=resolve(process.env.SOL_STUDIO_DIR??'../solfeggio-studio')
const {chromium}=createRequire(resolve(studio,'package.json'))('playwright')
const browser=await chromium.launch({executablePath:process.env.CHROME_PATH})
try {
  const page=await browser.newPage()
  const errors=[]
  page.setDefaultTimeout(5000)
  page.on('pageerror',e=>errors.push(String(e)))
  const data=readFileSync('app/build/host/display.bin')
  await page.addInitScript(frame=>{
    const port={name:'SOL-1 FM-1 MIDI 1',state:'connected',open:async()=>{},close:async()=>{}}
    const midi={inputs:new Map([[1,port]]),outputs:new Map([[2,port]])}
    window.drop=()=>{port.state='disconnected';midi.onstatechange()}
    port.send=q=>{
      if (q.length!==10 || q.slice(0,7).join()!=='240,125,83,79,76,68,1' ||
          q.slice(1,-1).reduce((a,b)=>a+b)%128!==0 || q[9]!==247) throw Error('Bad request')
      frame[7]=q[7]
      frame[234]=(-frame.slice(1,234).reduce((a,b)=>a+b))&127
      if (window.corrupt) frame[234]^=1
      port.onmidimessage({data:new Uint8Array(frame)})
    }
    Object.defineProperty(navigator,'requestMIDIAccess',{value:async()=>midi})
  },[...data.subarray(472,708)])
  await page.goto(pathToFileURL(resolve('site/display/index.html')).href)
  const click=id=>page.locator('#'+id).click()
  await click('demo')
  await page.waitForSelector('#pattern .head')
  for(const width of [320,390,768,1280,1920]) {
    await page.setViewportSize({width,height:800})
    assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth),String(width))
  }
  await click('style')
  await click('expand')
  await page.waitForFunction(()=>document.fullscreenElement || document.querySelector('#stage.wide'))
  await page.keyboard.press('f')
  await page.waitForFunction(()=>!document.fullscreenElement && !document.querySelector('#stage.wide'))
  await click('connect')
  await page.getByText('Live',{exact:true}).waitFor()
  assert.equal(await page.locator('#tones span').allTextContents().then(x=>x.join()),Array(9).fill(100).join())
  assert.equal(await page.locator('#pattern .track:first-child i:last-child.on').count(),1)
  await page.waitForFunction(()=>document.querySelector('#source').textContent.includes(' Hz'))
  const [accepted,sent]=(await page.locator('#source').textContent()).split(' · ').pop().split('/').map(Number)
  assert(accepted>1 && accepted===sent)
  await page.evaluate(()=>{window.corrupt=true})
  await page.getByText('Waiting',{exact:true}).waitFor()
  assert.equal(await page.locator('#pattern .head').count(),0)
  assert.equal(await page.locator('#source').textContent(),'Output envelope')
  await page.evaluate(()=>window.drop())
  await page.getByText('Offline',{exact:true}).waitFor()
  assert.deepEqual(errors,[])
  console.log('Big Screen: demo, five widths, fullscreen, host packet, stale data and disconnect OK')
} finally { await browser.close() }
