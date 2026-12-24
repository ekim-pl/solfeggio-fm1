// SPDX-License-Identifier: MPL-2.0
// Linux only. Explicit bench command, never run during make or CI.
// No download-mode commands. Only talk to the dedicated RAM image.
import assert from 'node:assert/strict'
import { execFileSync, spawn } from 'node:child_process'
import { createHash } from 'node:crypto'
import { closeSync, constants, mkdtempSync, openSync, readFileSync, readSync, writeFileSync, writeSync } from 'node:fs'
import { setTimeout as sleep } from 'node:timers/promises'
import { exerciseConflict } from '../../solfeggio-studio/scripts/conflict-scenario.mjs'
import { frame, getFrame, parseDiagnostics, parseSessionReport, readState, setFrame } from '../../solfeggio-studio/dist/link.js'
import { initialStudio } from '../../solfeggio-studio/dist/presets.js'

const name = 'SOL-1 LINK RAM'
const image = readFileSync('app/build/bench/link.bin')
const dir = mkdtempSync('app/build/bench/link-')
console.log('Waiting for', name, 'in', dir)
const until = performance.now() + 90000
let card
while (performance.now() < until) {
  const list = execFileSync('amidi', ['-l'], { encoding: 'utf8' })
  const ports = [...list.matchAll(/^IO\s+hw:(\d+),0,0\s+SOL-1 LINK RAM MIDI 1\s*$/gm)]
  if (ports.length) {
    assert.equal(ports.length, 1)
    card = ports[0][1]
    break
  }
  await sleep(150)
}
assert.ok(card, 'Dedicated MIDI port missing')
function checkCard() {
  const usb = readFileSync('/proc/asound/card' + card + '/stream0', 'utf8')
  assert.ok(usb.startsWith('ekim-pl ' + name + ' at '))
}
checkCard()
const midi = openSync('/dev/snd/midiC' + card + 'D0', constants.O_RDWR | constants.O_NONBLOCK)
checkCard()
const origin = performance.now()
const pcm = spawn('arecord', ['-q', '-D', 'hw:' + card + ',0', '-t', 'raw', '-d', '93',
  '-f', 'S16_LE', '-c2', '-r', '44100'], { stdio: ['ignore', 'pipe', 'inherit'], timeout: 97000 })
let bytes = 0, silent = true
pcm.stdout.on('data', chunk => {
  bytes += chunk.length
  if (chunk.some(value => value !== 0)) silent = false
})
const done = new Promise(resolve => pcm.on('close', resolve))
let id = 0
const nextId = () => ++id & 127
const trace = []
const now = () => Math.round(performance.now() - origin)

async function exchange(request, quiet = false) {
  const q = Buffer.from(request)
  assert.deepEqual([...q.subarray(0, 7)], [240, 125, 83, 79, 76, 49, 2])
  assert.ok([1, 2, 5, 13].includes(q[7]))
  assert.equal(q.length, q[7] === 2 ? 88 : 11)
  assert.equal(q.at(-1), 247)
  assert.ok(q.subarray(1, -1).every(b => b < 128))
  assert.equal(writeSync(midi, q), q.length)
  const entry = { sent: now(), command: q[7], id: q[8] }
  trace.push(entry)
  const data = Buffer.alloc(256)
  let n = 0
  while (now() - entry.sent < (quiet ? 180 : 800)) {
    await sleep(1)
    try {
      n += readSync(midi, data, n, data.length - n, null)
    } catch (e) {
      if (e.code === 'EAGAIN') continue
      throw e
    }
    if (!n) continue
    assert.ok(!quiet, 'Unexpected reply while Link off or invalid request')
    assert.equal(data[0], 240)
    if (data.indexOf(247, 0) < 0) continue
    const reply = new Uint8Array(data.subarray(0, n))
    assert.equal(reply.indexOf(247), n - 1)
    assert.equal(reply[8], q[8])
    assert.equal(reply.subarray(1, -1).reduce((a,b) => a+b, 0) % 128, 0)
    entry.reply = reply[7]
    entry.ms = now() - entry.sent
    return reply
  }
  if (!quiet) throw Error('Missing reply for ' + JSON.stringify(entry))
}

async function diagnostics() {
  const q = frame(5, nextId(), [], 2)
  const info = parseDiagnostics(await exchange(q), q[8])
  assert.equal(info?.source, 'target')
  assert.equal(info.build, '52414D31')
  assert.ok(info.bankReadOnly && info.preferencesReadOnly)
  return info
}
async function runReport() {
  const q = frame(13, nextId(), [], 2)
  const r = parseSessionReport(await exchange(q), q[8])
  assert.equal(r?.source, 'target')
  assert.equal(r.build, '52414D31')
  return r
}
async function scene(q = getFrame(nextId(), 2)) {
  const data = await exchange(q)
  const settings = readState(data, q[8], initialStudio)
  assert.ok(settings)
  return { settings, revision: data[84] + 128*data[85], data }
}

try {
  console.log('Checking startup with Link off')
  await sleep(500)
  await exchange(getFrame(nextId(), 2), true)
  await exchange(setFrame(initialStudio, nextId(), 1), true)
  await sleep(Math.max(0, 7500 - now()))
  const first = await diagnostics()
  assert.equal(first.revision, 1)
  assert.equal(first.playing, false)
  assert.equal(first.usbIn.active, true)
  const offset = now() - first.uptimeMs
  const at = async ms => sleep(Math.max(0, ms + offset - now()))
  const winner = await exerciseConflict(exchange)
  const after = await scene()
  assert.equal(after.revision, 2)
  assert.deepEqual([...after.data.slice(9,86)], winner.slice(9,86))
  console.log('One write accepted, stale edit rejected, both editors retained local changes')
  const corrupt = setFrame(initialStudio, nextId(), 2)
  corrupt[14] ^= 1
  await exchange(corrupt, true)
  assert.equal((await diagnostics()).revision, 2)

  // The device toggles GLO off, selects F32 and starts PLAY at 26.693 s.
  await at(27500)
  await exchange(setFrame(initialStudio, nextId(), 3), true)
  await exchange(getFrame(nextId(), 2), true)
  await exchange(frame(13, nextId(), [], 2), true)
  await at(31500)
  const original = await scene()
  assert.equal(original.revision, 3)
  assert.equal(original.settings.selected.length, 9)
  const start = await runReport()
  assert.ok(start.playing && start.activeBlocks - start.linkBlocks === 800)
  console.log('F32 ran for 800 blocks offline. Starting bidirectional traffic')
  let reads = 0, writes = 0, revision = original.revision
  let current = original.settings
  // Alternate a single level and restore it, keeping nine active layers.
  for (let i=0; i<1100; i++) {
    await at(31600 + i*50)
    const update = i % 10 === 0
    if (update) {
      current = { ...original.settings, levels: { ...original.settings.levels,
        174: writes % 2 ? original.settings.levels[174] : 87 } }
    }
    const q = update ? setFrame(current, nextId(), revision) : getFrame(nextId(), 2)
    const state = await scene(q)
    if (update) { writes++; revision++ } else reads++
    assert.equal(state.revision, revision)
    assert.deepEqual(setFrame(state.settings, 0, revision), setFrame(current, 0, revision))
  }
  const last = await scene()
  assert.deepEqual(last.data.slice(9,84), original.data.slice(9,84))
  await at(92000)
  const run = await runReport()
  assert.deepEqual(await runReport(), run)
  assert.equal(run.playing, false)
  assert.equal(run.activeBlocks, 11136)
  assert.equal(run.activeFrames, 11136*256)
  assert.equal(run.linkBlocks, 10336)
  assert.ok(run.recentSceneBlocks >= 9400)
  for (const k of ['nineLayerBlocks', 'allFxBlocks', 'captureBlocks'])
    assert.equal(run[k], run.activeBlocks, k)
  for (const k of ['overBudget','xruns','usbInErrors','usbOutErrors']) assert.equal(run[k], 0, k)
  const info = await diagnostics()
  assert.equal(info.revision, revision)
  assert.equal(info.xruns, 0)
  assert.equal(await done, 0)
  assert.ok(silent && bytes === 93*44100*4)
  assert.equal(trace.filter(t => t.reply === undefined).length, 6)
  const result = {
    imageSHA256: createHash('sha256').update(image).digest('hex'),
    editors: { accepted: 1, conflicts: 1, localEditsRetained: true },
    ignored: trace.filter(t => t.reply === undefined).length,
    reads, writes, silentBytes: bytes, maxReplyMs: Math.max(...trace.map(t => t.ms ?? 0)),
    info, run
  }
  writeFileSync(dir+'/result.json', JSON.stringify(result, null, 2)+'\n')
  console.log('Passed', dir, { reads, writes, peakUs: info.peakUs, errors: run.usbInErrors })
} finally {
  closeSync(midi)
  if (pcm.exitCode === null) pcm.kill()
  writeFileSync(dir+'/trace.json', JSON.stringify(trace, null, 2)+'\n')
}
