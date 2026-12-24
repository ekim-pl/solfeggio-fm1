// SPDX-License-Identifier: MPL-2.0
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { studioModule } from './studio.mjs'

const { cabinLayers, parseCabin } = await studioModule('cabin')
const vector = JSON.parse(execFileSync('app/build/host/cabin-contract', ['--vector'], { encoding: 'utf8' }))
assert.deepEqual(vector, { schema: 'sol1.cabin/1', seed: 12345, levels: [10, 20, 30, 40, 50, 60, 70, 80] })
assert.deepEqual(parseCabin(vector), vector)
assert.deepEqual(cabinLayers, ['window', 'roof', 'fire', 'wind', 'thunder', 'vinyl', 'tape', 'room'])
console.log('Cozy Cabin v1 vector agrees between Core and Studio')
