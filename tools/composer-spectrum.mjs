// SPDX-License-Identifier: MPL-2.0
// Inspect a 44.1 kHz stereo S16_LE USB capture with PLAY starting during
// the first second, and at least one full silent second after STOP.
// A bin shared by a tone and a key cannot distinguish their contributions.
import { closeSync, fstatSync, openSync, readSync } from 'node:fs'

const rate=44100
const [path,seconds,...notes]=process.argv.slice(2)
const duration=Number(seconds)
const keys=notes.map(Number)
if (!path || !Number.isSafeInteger(duration) || duration<2 || !keys.length ||
    keys.some(f=>!Number.isInteger(f) || f<=0 || f>=rate/2)) {
  throw Error('Usage: node tools/composer-spectrum.mjs recording.raw play-seconds key-Hz [key-Hz ...]')
}
const tones=[174,285,396,417,528,639,741,852,963]
const bins=[...new Set([...tones,...keys])].map(hz=>({
  hz, c:2*Math.cos(2*Math.PI*hz/rate), min:Infinity, max:0, below:0,
}))
const fd=openSync(path,'r')
const buffer=Buffer.alloc(4*rate)
const data=new Int16Array(buffer.buffer,buffer.byteOffset,2*rate)
function readAt(offset) {
  if (readSync(fd,buffer,0,buffer.length,offset)!==buffer.length) throw Error('Short read')
  if (new Uint8Array(new Uint16Array([1]).buffer)[0]===0) buffer.swap16()
}
let peak=0,longestSilence=0,zeros=0
try {
  const size=fstatSync(fd).size
  if (size%4 || size<(duration+1)*buffer.length) throw Error('Truncated capture')
  for (let second=1;second<duration;second++) {
    readAt(second*buffer.length)
    for (let i=0;i<data.length;i+=2) {
      peak=Math.max(peak,Math.abs(data[i]),Math.abs(data[i+1]))
      zeros=data[i] || data[i+1] ? 0 : zeros+1
      longestSilence=Math.max(longestSilence,zeros)
    }
    // Goertzel at integer frequencies over one device-clock second.
    for (const bin of bins) {
      const c=bin.c
      for (let channel=0;channel<2;channel++) {
        let a=0,b=0
        for (let j=channel;j<data.length;j+=2) {
          const y=data[j]+c*a-b
          b=a
          a=y
        }
        const level=2*Math.hypot(a-.5*c*b,Math.sqrt(1-.25*c*c)*b)/rate
        bin.min=Math.min(bin.min,level)
        bin.max=Math.max(bin.max,level)
        if (level<=2) bin.below++
      }
    }
  }
  readAt(size-buffer.length)
  if (data.some(Boolean)) throw Error('Signal after STOP')
} finally { closeSync(fd) }
console.log(JSON.stringify({windowsPerChannel:duration-1,peak,longestSilence,
  frequencies:bins.map(({hz,min,max,below})=>({hz,min:+min.toFixed(3),max:+max.toFixed(3),below}))}))
if (peak>=32767 || longestSilence>=256 || bins.some(b=>b.below)) process.exitCode=1
