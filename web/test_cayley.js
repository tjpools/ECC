"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const vm = require("node:vm");

function createLab() {
  const html = fs.readFileSync(path.join(__dirname, "index.html"), "utf8");
  const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
  const elements = {};
  const drawing = new Proxy({}, {
    get(target, name) {
      if (name === "getImageData") return () => ({});
      return target[name] || (() => {});
    }
  });
  for (const id of ["cv", "curve", "info", "walk", "walk3d", "clear",
    "alice-private", "bob-private", "ecdh-run", "ecdh-result",
    "cayley-cyclic", "cyclic-detail", "cayley-composite", "composite-detail",
    "cayley-product", "product-detail"]) {
    elements[id] = {
      width: id === "cv" ? 679 : 480, height: id === "cv" ? 679 : 480,
      clientWidth: 480, clientHeight: 480, clientLeft: 1, clientTop: 1,
      value: id === "alice-private" ? "7" : id === "bob-private" ? "11" :
        id === "curve" ? "0" : "", textContent: "", listeners: {},
      getContext: () => drawing,
      getBoundingClientRect: () => ({ left: 0, top: 0 }),
      addEventListener(type, handler) { this.listeners[type] = handler; }
    };
  }
  let cleared = 0;
  const context = vm.createContext({
    document: { getElementById: id => elements[id] },
    setInterval: () => 1,
    clearInterval: () => { cleared++; }
  });
  vm.runInContext(script, context);
  return { elements, context, cleared: () => cleared };
}

test("toy ECDH computes matching shared points", () => {
  const { elements } = createLab();
  assert.match(elements["ecdh-result"].textContent, /Alice keeps a = 7/);
  assert.match(elements["ecdh-result"].textContent, /Shared point:/);
  assert.match(elements["ecdh-result"].textContent, /a\(bG\) = b\(aG\) = abG/);
});

test("toy ECDH rejects invalid private scalars", () => {
  const { elements } = createLab();
  elements["alice-private"].value = "0";
  elements["ecdh-run"].listeners.click();
  assert.equal(elements["ecdh-result"].textContent,
    "Private scalars must be integers from 1 to 102.");
});

function clickCell(canvas, row, col, count) {
  canvas.listeners.click({
    clientX: 1 + (col + 0.5) * 480 / count,
    clientY: 1 + (row + 0.5) * 480 / count
  });
}

test("composite cyclic table represents all sums modulo 100", () => {
  const { context } = createLab();
  const failures = vm.runInContext(`(() => {
    const table = buildCayley(CURVES[1], false);
    let failures = 0;
    for (let i = 0; i < 100; i++)
      for (let j = 0; j < 100; j++)
        if (table.sums[i][j] !== (i + j) % 100) failures++;
    return failures;
  })()`, context);
  assert.equal(failures, 0);
});

test("table clicks switch curves, stop walks, and show tangent or vertical lines", () => {
  const lab = createLab();
  const { elements } = lab;
  elements.walk3d.listeners.click();
  clickCell(elements["cayley-composite"], 1, 1, 100);
  assert.equal(lab.cleared(), 1);
  assert.equal(elements.curve.value, "1");
  assert.match(elements.info.textContent, /P = \(1, 3\)\nQ = \(1, 3\)/);
  assert.match(elements.info.textContent, /Doubling: tangent slope/);

  clickCell(elements["cayley-product"], 50, 50, 100);
  assert.equal(elements.curve.value, "2");
  assert.match(elements.info.textContent, /P = \(17, 0\)\nQ = \(17, 0\)/);
  assert.match(elements.info.textContent, /vertical \(x = 17\)/);
  assert.match(elements.info.textContent, /P \+ Q = O/);

  clickCell(elements["cayley-cyclic"], 1, 2, 103);
  assert.equal(elements.curve.value, "0");
  assert.match(elements.info.textContent, /P = \(0, 83\)\nQ = \(86, 44\)/);
  assert.match(elements.info.textContent, /Chord slope/);
  assert.match(elements.info.textContent, /P \+ Q = \(38, 38\)/);
});

test("identity cells and keyboard activation show the selected sum safely", () => {
  const { elements } = createLab();
  clickCell(elements["cayley-composite"], 0, 1, 100);
  assert.equal(elements.curve.value, "1");
  assert.match(elements.info.textContent, /P = O \(infinity\)\nQ = \(1, 3\)/);
  assert.match(elements.info.textContent, /P \+ Q = \(1, 3\)/);

  clickCell(elements["cayley-cyclic"], 0, 0, 103);
  assert.equal(elements.curve.value, "0");
  assert.match(elements.info.textContent, /P \+ Q = O \(infinity\)/);
  const canvas = elements["cayley-cyclic"];
  canvas.listeners.keydown({ key: "ArrowRight", preventDefault() {} });
  canvas.listeners.keydown({ key: "Enter", preventDefault() {} });
  assert.match(elements.info.textContent, /P = O \(infinity\)\nQ = \(0, 83\)/);
});
