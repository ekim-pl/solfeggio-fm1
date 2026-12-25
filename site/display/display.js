// SPDX-License-Identifier: MPL-2.0
'use strict'
const el = id => document.getElementById(id)
const tones = [174,285,396,417,528,639,741,852,963]
const cabin = ['Glass','Roof','Fire','Wind','Thunder','Vinyl','Tape','Room','Tones']
const tracks = [...cabin,'Kick','Snare','Hat','Clap','Tom','Bell']
const prefix = [125,83,79,76,68,1]
const sum = bytes => bytes.reduce((a,b) => a+b,0)
const clock = seconds => [Math.floor(seconds/60),seconds%60].map(x => String(x).padStart(2,'0')).join(':')
const instructions = el('help').textContent
const stage = el('stage')
const canvas = document.querySelector('canvas')
const ctx = canvas.getContext('2d')
const levels = new Float32Array(16)
const target = new Float32Array(16)
const meters = []
for (const [id,names] of [['tones',tones],['cabin',cabin]]) {
  for (const name of names) {
    const row = document.createElement('div')
    row.className = 'row'
    row.innerHTML = '<label>'+name+'</label><i></i><span>0</span>'
    el(id).append(row)
    meters.push(row)
  }
}
const grid = tracks.map(name => {
  const row = document.createElement('div')
  row.className = 'track'
  row.innerHTML = '<span>'+name+'</span>'+'<i></i>'.repeat(64)
  el('pattern').append(row)
  return [...row.querySelectorAll('i')]
})

function show(m) {
  const number = i => m[i]+128*m[i+1]
  const flags = m[8], run = flags&1
  const mode = flags&64?'Project':flags&32?'Drums':flags&16?'Keys':flags&2?'Cozy Cabin':'Mixer'
  el('transport').textContent = run?'Playing · '+mode:'Stopped'
  if (demo) el('source').textContent='Demo · simulated signal'
  el('elapsed').textContent = clock(number(11)+16384*m[13])
  el('left').textContent = number(14)?clock(number(14)):'—'
  el('tempo').textContent = number(9)+' BPM'
  el('peak').textContent = (number(16)/1000).toFixed(2)+' ms'
  el('late').textContent = number(18)
  el('late').classList.toggle('warn',!!number(18))
  el('link').textContent = flags&8?'On':'Off'
  el('bed').textContent = run && flags&2?'Active · %':'Settings · %'
  meters.forEach((row,i) => {
    row.style.setProperty('--level',m[20+i]+'%')
    row.lastChild.textContent = m[20+i]
  })
  grid.forEach((cells,i) => {
    const pos = 38+12*i
    const moving = run && (i<9?flags&2:!(flags&16))
    cells.forEach((cell,j) => {
      const hit = m[pos+2+Math.floor(j/7)] & (1<<(j%7))
      const state = j>=m[pos]?'off':moving && j===m[pos+1]?'head':hit?'on':''
      if (cell.className!==state) cell.className=state
    })
  })
  for (let i=0;i<16;i++) target[i]=run?m[218+i]/127:0
}

let input,output,access,timer,demo=false,seq=0,pending=-1,last=0,epoch=0
let sent=0,received=0,sampleStart=0,sampleCount=0,rate=''
function status(text,hint='',live=false) {
  el('status').textContent=text
  el('status').dataset.live=live
  el('help').textContent=hint
  el('help').hidden=!hint
}
function clear() {
  show(new Uint8Array(236))
  el('source').textContent='Output envelope'
  sampleStart=sampleCount=0
  rate=''
  levels.fill(0)
  el('transport').textContent='Standby'
  for (const id of ['elapsed','tempo','peak','late','link']) el(id).textContent='—'
}
function stop(message=instructions) {
  epoch++
  clearInterval(timer)
  pending=-1
  sent=received=0
  if (access) access.onstatechange=null
  if (input) input.onmidimessage=null
  for (const port of [input,output]) port?.close().catch(()=>{})
  input=output=access=null
  demo=false
  el('connect').disabled=false
  el('connect').textContent='Connect FM-1'
  el('demo').textContent='Demo'
  clear()
  status('Offline',message)
}
function receive({data:m}) {
  if (m.length!==236 || m[0]!==240 || m[235]!==247 || m[7]!==pending ||
      !prefix.every((v,i)=>m[i+1]===v) || m.subarray(1,235).some(x=>x>127) ||
      sum(m.subarray(1,235))%128 || m.subarray(20,38).some(x=>x>100)) return
  for (let i=38;i<218;i+=12) if (!m[i] || m[i]>64 || m[i+1]>63) return
  pending=-1
  last=performance.now()
  received++
  if (!sampleStart) sampleStart=last
  else sampleCount++
  if (last-sampleStart>=1000) {
    rate=(1000*sampleCount/(last-sampleStart)).toFixed(1)+' Hz · '
    sampleStart=last
    sampleCount=0
  }
  el('source').textContent='DASH · '+rate+received+'/'+sent
  status('Live', '', true)
  show(m)
}
function poll() {
  if (performance.now()-last>1200) {
    clear()
    status('Waiting',instructions)
  }
  const msg=[...prefix,seq=(seq+1)&127]
  pending=seq
  sent++
  try { output.send([240,...msg,(-sum(msg))&127,247]) }
  catch { stop('MIDI connection lost. Reconnect the instrument.') }
}
el('connect').onclick=async()=>{
  if (input) return stop()
  stop()
  if (!navigator.requestMIDIAccess) return status('Unavailable','Use a Web MIDI browser on HTTPS or localhost.')
  const session=epoch
  el('connect').disabled=true
  try {
    const midi=await navigator.requestMIDIAccess({sysex:true})
    if (session!==epoch) return
    const devices=ports=>[...ports.values()].filter(p=>p.state==='connected' && /\bSOL-1\b/i.test(p.name))
    const ins=devices(midi.inputs),outs=devices(midi.outputs)
    if (ins.length!==1 || outs.length!==1) return stop('Connect exactly one SOL-1 FM-1 over USB and try again.')
    access=midi
    input=ins[0]
    output=outs[0]
    access.onstatechange=()=>{
      if (input?.state==='disconnected'||output?.state==='disconnected') stop('USB disconnected.')
    }
    await Promise.all([input.open(),output.open()])
    if (session!==epoch) return
    input.onmidimessage=receive
    el('connect').textContent='Disconnect'
    el('connect').disabled=false
    status('Waiting',instructions)
    last=performance.now()
    timer=setInterval(poll,100)
    poll()
  } catch { if (epoch===session) stop('Allow SysEx access and close other applications using the MIDI port.') }
}
el('demo').onclick=()=>{
  const wasDemo=demo
  stop()
  if (wasDemo) return
  demo=true
  el('demo').textContent='End demo'
  status('Demo','Simulated data · no device connected')
  const m=new Uint8Array(236)
  m[8]=3; m[9]=84; m[17]=24
  m.set([36,0,45,57,96,60,0,65,21,80,40,58,18,0,12,0,60,82],20)
  let t=0
  function tick() {
    m[11]=Math.floor(t/10)%128
    for (let i=0;i<15;i++) {
      const p=38+12*i
      m[p]=[64,48,32,16][i%4]
      m[p+1]=Math.floor(t*.56)%m[p]
      for(let j=0;j<m[p];j++) if ((j*7+i*3)%13<2) m[p+2+Math.floor(j/7)]|=1<<(j%7)
    }
    for (let i=0;i<16;i++) m[218+i]=Math.floor(42+36*Math.sin(i*.65+t*.3)+30*(1-t%7/7))
    t++
    show(m)
  }
  tick()
  timer=setInterval(tick,100)
}

let orbit=false,hide,phase=0,previous=0
el('style').onclick=()=>{
  orbit=!orbit
  el('style').textContent=orbit?'Horizon':'Orbit'
}
function reveal() {
  clearTimeout(hide)
  stage.classList.remove('quiet')
  if (document.fullscreenElement || stage.classList.contains('wide'))
    hide=setTimeout(()=>stage.classList.add('quiet'),2200)
}
function resizeMode() {
  el('expand').textContent=document.fullscreenElement||stage.classList.contains('wide')?'Exit':'Full screen'
  reveal()
}
async function expand() {
  if (document.fullscreenElement) return document.exitFullscreen()
  if (stage.classList.contains('wide')) stage.classList.remove('wide')
  else {
    try { await stage.requestFullscreen() }
    catch { stage.classList.add('wide') }
  }
  resizeMode()
}
el('expand').onclick=expand
document.addEventListener('fullscreenchange',resizeMode)
stage.addEventListener('pointermove',reveal)
stage.addEventListener('pointerdown',reveal)
document.addEventListener('keydown',e=>{
  if (e.repeat || e.altKey || e.ctrlKey || e.metaKey) return
  if (e.key.toLowerCase()==='f' || (e.key==='Escape' && stage.classList.contains('wide'))) expand()
})
window.addEventListener('pagehide',()=>stop())
const reduced=matchMedia('(prefers-reduced-motion: reduce)')
const tau=Math.PI*2
function draw(now) {
  requestAnimationFrame(draw)
  const dt=Math.min(100,now-previous)
  if (dt<(reduced.matches?100:30)) return
  previous=now
  const w=canvas.clientWidth,h=canvas.clientHeight
  const ratio=Math.min(2,window.devicePixelRatio||1)
  if (canvas.width!==Math.round(w*ratio)||canvas.height!==Math.round(h*ratio)) {
    canvas.width=Math.round(w*ratio)
    canvas.height=Math.round(h*ratio)
  }
  ctx.setTransform(ratio,0,0,ratio,0,0)
  let energy=0
  for(let i=0;i<16;i++) {
    levels[i]+=(target[i]-levels[i])*(1-Math.exp(-dt/(target[i]>levels[i]?65:230)))
    energy+=levels[i]/16
  }
  if (!reduced.matches) phase+=dt*.001*(.14+energy)
  const r=Math.min(w,h)
  const sky=ctx.createRadialGradient(w/2,h*.54,0,w/2,h*.54,Math.max(h*.7,w*.48))
  sky.addColorStop(0,orbit?'#263357':'#174e50')
  sky.addColorStop(.6,'#0d232e')
  sky.addColorStop(1,'#060e17')
  ctx.fillStyle=sky
  ctx.fillRect(0,0,w,h)
  ctx.globalCompositeOperation='lighter'
  for(let i=0;i<200;i++) {
    ctx.fillStyle='rgba(190,227,255,'+(.12+.26*levels[i%16])+')'
    ctx.fillRect(((i*73.71)%211)/211*w,((i*i*1.17)%229)/229*h,1,1)
  }
  const lines=orbit?46:32
  for(let k=0;k<lines;k++) {
    const z=k/(lines-1)
    ctx.beginPath()
    for(let i=0;i<=320;i++) {
      const t=i/320,a=t*tau
      const u=t*16,j=Math.floor(u),f=u-j
      const v=levels[j%16]*(1-f)+levels[(j+1)%16]*f
      if (orbit) {
        const d=r*(.16+.2*z+(.023+.05*energy)*Math.sin(5*a+phase+z*4)+.04*v*Math.cos(9*a-phase*2))
        ctx.lineTo(w/2+d*Math.cos(a),h/2+d*Math.sin(a))
      } else {
        const swell=Math.sin(a*2+phase+3*z)*.06+Math.cos(a*3.5-phase*.7-z*6)*.035
        const ridge=.5+.3*z+swell-(.16+v*.28)*Math.sin(Math.PI*t)*(.65+.35*Math.cos(a*3+phase+z*5))
        ctx.lineTo(t*w,h*ridge)
      }
    }
    ctx.lineWidth=k%8?1:1.55
    ctx.strokeStyle='hsla('+(orbit?260-98*z:155+65*z)+',85%,65%,'+(.13+.32*z+.2*energy)+')'
    ctx.stroke()
  }
  ctx.globalCompositeOperation='source-over'
}
requestAnimationFrame(draw)
