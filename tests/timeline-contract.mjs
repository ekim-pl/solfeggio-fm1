// SPDX-License-Identifier: MPL-2.0
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { studioModule } from './studio.mjs'

const { duration, interpolate } = await studioModule('timeline')
const vector = JSON.parse(execFileSync('app/build/host/timeline-contract', {encoding:'utf8'}))
assert.deepEqual(vector.seconds, ['FREE','SYNC'].flatMap(mode =>
  [60,90].map(bpm => duration(mode,60,30,bpm))))
assert.deepEqual(vector.quarter, ['STEP','LINEAR','SMOOTH','EXP','LOG'].map(curve =>
  Math.round(interpolate(curve, 0, 100, 1, 4))))
console.log('Core and Studio agree on timeline reference values')
