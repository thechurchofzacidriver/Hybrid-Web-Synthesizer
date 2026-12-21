#!/usr/bin/env node
/**
 * Smoke test for the JUCE 8 WebView bridge logic inside web/index.html.
 * Verifies all 47 params round-trip cleanly, LFO1 route summing works,
 * and host->UI updates never echo setParam back to C++ (anti-feedback guard).
 */
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const root = path.resolve(__dirname, "..");
const html = fs.readFileSync(path.join(root, "web", "index.html"), "utf8");

// Extract the bridge block verbatim from web/index.html
const startMark = "/* JUCE 8 native plugin bridge";
const endMark = "/* audio glue */";
const sIdx = html.indexOf(startMark);
const eIdx = html.indexOf(endMark);
assert.ok(sIdx > 0 && eIdx > sIdx, "Could not locate JUCE bridge block in web/index.html");
const bridgeCode = html.slice(sIdx, eIdx);

// Minimal mocked store & window.__JUCE__.backend
const emitted = [];
const listeners = {};
const storeData = {
  master: 0.78,
  glide: 0,
  algo: 1,
  feedback: 0.12,
  engA: { level: 0.85 },
  engB: {
    type: "wt",
    level: 0.55,
    width: 0.6,
    env: { a: 0.008, r: 0.35 },
    modal: { exc: "strike", decay: 1.4, geo: 0.3, damp: 0.4, bright: 0.6 },
    wt: { pos: 0.2, morph: 0.3, fold: 0.15, detune: 8 },
    va: { pwm: 0.3, detune: 12 },
  },
  ops: [{}, { level: 0.35, ratio: 1.0 }],
  util: { sub: 0.18 },
  filter: { type: "lowpass", cutoff: 3200, q: 1.2, drive: 0.15 },
  lfos: [{ wave: "sine", rate: 5.0, retrig: false }],
  mod: {
    routes: [
      { src: "lfo1", dst: "pitch", amt: 0.1 },
      { src: "lfo1", dst: "pitch", amt: 0.05 },
      { src: "lfo1", dst: "cutoff", amt: -0.25 },
      { src: "lfo1", dst: "index", amt: 0.3 },
      { src: "lfo1", dst: "amp", amt: 0.4 },
    ],
  },
  fx: {
    chorus: { on: false, rate: 0.6, depth: 0.5, mix: 0.35 },
    delay: { mix: 0.2, time: 0.28, feedback: 0.32 },
    reverb: { on: true, size: 2.2, damp: 0.5, mix: 0.24 },
  },
  drum: { level: 0.7 },
};

const getByPath = (p) => p.split(".").reduce((o, k) => (o == null ? undefined : o[k]), storeData);
const setByPath = (p, v) => {
  const parts = p.split(".");
  let o = storeData;
  for (let i = 0; i < parts.length - 1; i++) {
    if (o[parts[i]] == null) o[parts[i]] = {};
    o = o[parts[i]];
  }
  o[parts[parts.length - 1]] = v;
  // Simulate store.subscribe forwarding back into bridge
  sandbox.pushMappedParamsToJuce(p);
};

const sandbox = {
  console,
  Math,
  Number,
  Array,
  Object,
  Map,
  Promise,
  document: { body: { classList: { added: [], add(c) { this.added.push(c); } } } },
  window: {
    __JUCE__: {
      backend: {
        addEventListener(name, fn) { (listeners[name] = listeners[name] || []).push(fn); },
        emitEvent(name, payload) { emitted.push({ name, payload }); },
      },
    },
  },
  S: getByPath,
  store: { get: getByPath, set: setByPath },
};
vm.createContext(sandbox);
vm.runInContext(bridgeCode, sandbox);

// 1. Plugin mode detected and body class set
assert.equal(vm.runInContext("IS_JUCE_PLUGIN", sandbox), true, "IS_JUCE_PLUGIN should be true");
assert.ok(sandbox.document.body.classList.added.includes("is-juce-plugin"), "body class missing");

// 2. Round-trip every single param definition
const defs = vm.runInContext("CHROMA_PARAM_DEFS", sandbox);
assert.ok(defs.length === 47, `Expected 47 params, got ${defs.length}`);
for (const def of defs) {
  if (def.type === "choice") {
    def.webChoices.forEach((wc, idx) => {
      assert.equal(sandbox._webPathToCppValue(def, wc), idx);
      assert.equal(sandbox._cppValueToWebValue(def, idx), wc);
    });
  } else if (def.type === "bool") {
    assert.equal(sandbox._webPathToCppValue(def, true), 1);
    assert.equal(sandbox._webPathToCppValue(def, false), 0);
    assert.equal(sandbox._cppValueToWebValue(def, 1), true);
    assert.equal(sandbox._cppValueToWebValue(def, 0), false);
  } else if (def.type === "int") {
    assert.equal(sandbox._webPathToCppValue(def, def.min), def.min);
    assert.equal(sandbox._cppValueToWebValue(def, def.max), def.max);
  } else {
    assert.equal(sandbox._webPathToCppValue(def, def.default), def.default);
    assert.equal(sandbox._cppValueToWebValue(def, def.default), def.default);
  }
}

// 3. LFO1 route summing
emitted.length = 0;
sandbox.pushLfo1RoutesToJuce();
const byId = Object.fromEntries(emitted.map((e) => [e.payload.params[0], e.payload.params[1]]));
assert.ok(Math.abs(byId.lfo1Pitch - 0.15) < 1e-6, `lfo1Pitch=${byId.lfo1Pitch}`);
assert.ok(Math.abs(byId.lfo1Cutoff - -0.25) < 1e-6, `lfo1Cutoff=${byId.lfo1Cutoff}`);
assert.ok(Math.abs(byId.lfo1FmIndex - 0.3) < 1e-6, `lfo1FmIndex=${byId.lfo1FmIndex}`);
assert.ok(Math.abs(byId.lfo1Amp - 0.4) < 1e-6, `lfo1Amp=${byId.lfo1Amp}`);

// 4. Anti-feedback: host -> UI must NOT emit any setParam back to C++
emitted.length = 0;
sandbox.window.__CHROMA_FROM_HOST__({ cutoff: 1200, chorusOn: 1, engBType: 3, algo: 5 });
assert.equal(emitted.length, 0, `Expected 0 echoed events, got ${emitted.length}`);
assert.equal(getByPath("filter.cutoff"), 1200);
assert.equal(getByPath("fx.chorus.on"), true);
assert.equal(getByPath("engB.type"), "va");
assert.equal(getByPath("algo"), 5);

// 5. UI -> C++ must emit setParam normally
emitted.length = 0;
setByPath("filter.cutoff", 5400);
assert.equal(emitted.length, 1);
assert.equal(emitted[0].payload.name, "setParam");
assert.equal(emitted[0].payload.params[0], "cutoff");
assert.equal(emitted[0].payload.params[1], 5400);

console.log(`OK: JUCE bridge smoke test passed (${defs.length} params, LFO1 routing, anti-feedback guard)`);
