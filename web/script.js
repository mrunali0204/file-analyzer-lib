/* File Analyzer: connects the page to the C engine (WebAssembly).
   It adds its own results panel, so index.html and style.css stay unchanged. */
"use strict";

// 1) Page elements
const fileInput = document.getElementById("fileInput");
const dropArea = document.getElementById("dropArea");
const fileName = document.getElementById("fileName");
const MAX = 20 * 1024 * 1024;
let engine = null, current = null, latest = 0, pending = null;

// 2) Results panel, inserted after the upload section
const style = document.createElement("style");
style.textContent = `
#results{padding:60px 8%;max-width:1150px;margin:auto}
#results h3{margin:28px 0 12px}
.r-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:13px}
.r-card{padding:18px;background:#111d31;border:1px solid #253650;border-radius:12px;min-width:0}
.r-card small{display:block;color:#94a3b8}
.r-card b{font-size:23px;color:#93c5fd}
.r-two{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:22px}
.r-row{display:grid;grid-template-columns:90px 1fr 50px;gap:10px;align-items:center;font-size:12px;margin:6px 0}
.r-row span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.r-row i{display:block;height:10px;border-radius:6px;background:linear-gradient(90deg,#3b82f6,#8b5cf6)}
#results button{margin:0 10px 0 0;border:0;color:#fff;cursor:pointer}`;
document.head.append(style);

const results = document.createElement("section");
results.id = "results";
results.hidden = true;
results.innerHTML = `
  <h2 id="r-title"></h2>
  <h3>Statistics</h3><div class="r-grid" id="r-stats"></div>
  <h3 id="r-visual">Character types</h3>
  <div id="r-donut" style="width:200px;height:200px;border-radius:50%"></div><p id="r-legend"></p>
  <div class="r-two">
    <div><h3>Top words</h3><div id="r-words"></div></div>
    <div><h3>Top characters</h3><div id="r-chars"></div></div>
  </div>
  <h3 id="r-export">Download report</h3>
  <button class="upload-button" data-f="0">TXT</button>
  <button class="upload-button" data-f="1">CSV</button>
  <button class="upload-button" data-f="2">JSON</button>
  <h3 id="r-diff">Compare with another file</h3>
  <input type="file" id="r-other">
  <p id="r-compare" role="status"></p>`;
document.getElementById("upload").after(results);
const $ = (id) => document.getElementById(id);

// 3) Load the engine
const loader = document.createElement("script");
loader.src = "wasm/analyzer.js";
loader.onload = async () => {
  engine = await createAnalyzer();
  if (current) analyze();
};
loader.onerror = () => { fileName.textContent = "Engine missing: web/wasm/analyzer.js was not found."; };
document.body.append(loader);

// 4) Call C: copy the bytes in, run, free the memory
function withBytes(buffers, run) {
  const pointers = buffers.map((b) => {
    const p = engine._malloc(b.length || 1);
    engine.HEAPU8.set(b, p);
    return p;
  });
  try { return run(pointers); } finally { pointers.forEach((p) => engine._free(p)); }
}

function text(fn, extraTypes = [], extra = []) {
  return withBytes([current.bytes], ([p]) => {
    const out = engine.ccall(fn, "number", ["number", "number", ...extraTypes],
                             [p, current.bytes.length, ...extra]);
    if (!out) throw new Error("analysis failed");
    const value = engine.UTF8ToString(out);
    engine._free(out);
    return value;
  });
}
const report = (f) => text("fa_report", ["string", "number"], [current.name, f]);

// 5) Show results
function cards(rows) {
  $("r-stats").replaceChildren(...rows.map(([label, value]) => {
    const card = document.createElement("div");
    card.className = "r-card";
    const small = document.createElement("small"), big = document.createElement("b");
    small.textContent = label;
    big.textContent = value.toLocaleString();
    card.append(small, big);
    return card;
  }));
}

function bars(box, rows) {
  const max = rows.length ? rows[0][1] : 1;
  box.replaceChildren(...rows.map(([label, count]) => {
    const row = document.createElement("div"), name = document.createElement("span"),
          track = document.createElement("div"), bar = document.createElement("i"),
          number = document.createElement("span");
    row.className = "r-row";
    name.textContent = label;
    number.textContent = count;
    bar.style.width = (count / max) * 100 + "%";
    track.append(bar);
    row.append(name, track, number);
    return row;
  }));
}

function analyze() {
  try {
    const s = JSON.parse(report(2));
    const d = JSON.parse(text("fa_details"));
    $("r-title").textContent = current.name + " (" + d.type + ")";
    cards([["Bytes", s.bytes], ["UTF-8 characters", s.code_points], ["Lines", s.lines],
      ["Words", s.words], ["Letters", s.letters], ["Digits", s.digits],
      ["Whitespace", s.whitespace], ["Special", s.special], ["Longest line", s.longest_line],
      ["Shortest line", s.shortest_line], ["Average word length", s.average_word_length],
      ["Paragraphs", d.paragraphs], ["Sentences", d.sentences]]);
    let start = 0;
    const slices = [], labels = [];
    [["Letters", s.letters, "#3b82f6"], ["Digits", s.digits, "#f59e0b"],
     ["Whitespace", s.whitespace, "#22c55e"], ["Special", s.special, "#8b5cf6"]].forEach(([label, n, color]) => {
      const end = start + (n / (s.bytes || 1)) * 100;
      slices.push(`${color} ${start}% ${end}%`);
      start = end;
      const item = document.createElement("span");
      item.style.cssText = `color:${color};margin-right:16px`;
      item.textContent = `● ${label}: ${n.toLocaleString()}`;
      labels.push(item);
    });
    $("r-donut").style.background = s.bytes ? `conic-gradient(${slices})` : "#253650";
    $("r-legend").replaceChildren(...labels);
    bars($("r-words"), d.words);
    bars($("r-chars"), d.chars);

    // Turn the hero preview card into real values
    document.querySelector(".preview-label").textContent = "YOUR FILE";
    document.querySelector(".preview-file h4").textContent = current.name;
    document.querySelector(".preview-file p").textContent = d.type + " · " + s.bytes.toLocaleString() + " bytes";
    document.querySelector(".file-icon").textContent = d.type.slice(0, 4).toUpperCase();
    const values = [s.lines, s.words, s.code_points, s.bytes];
    document.querySelectorAll(".preview-stat h2").forEach((el, i) => { el.textContent = values[i].toLocaleString(); });
    document.querySelector(".preview-footer").lastChild.textContent = " Analysis complete";

    $("r-compare").textContent = $("r-other").value = "";
    results.hidden = false;
    (pending || results).scrollIntoView({ behavior: "smooth" });
    pending = null;
  } catch (error) {
    fileName.textContent = "Could not analyze this file: " + error.message;
  }
}

// 6) Choosing or dropping a file
async function choose(file) {
  if (!file) return;
  const ticket = ++latest;
  results.hidden = true;
  current = null;
  if (file.size > MAX) { fileName.textContent = "Choose a file of 20 MB or less."; return; }
  fileName.textContent = "Selected: " + file.name;
  const bytes = new Uint8Array(await file.arrayBuffer());
  if (ticket !== latest) return;
  current = { name: file.name, bytes };
  if (engine) analyze();
}
fileInput.addEventListener("change", () => { choose(fileInput.files[0]); fileInput.value = ""; });
["dragenter", "dragover", "dragleave", "drop"].forEach((type) =>
  dropArea.addEventListener(type, (event) => {
    event.preventDefault();
    dropArea.classList.toggle("drag-over", type === "dragenter" || type === "dragover");
    if (type === "drop") choose(event.dataTransfer.files[0]);
  }));

// 7) Downloads and comparison
results.querySelectorAll("button[data-f]").forEach((button) =>
  button.addEventListener("click", () => {
    const f = Number(button.dataset.f);
    const link = document.createElement("a");
    link.href = URL.createObjectURL(new Blob([report(f)]));
    link.download = "report." + ["txt", "csv", "json"][f];
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 1000);
  }));

$("r-other").addEventListener("change", async (event) => {
  const other = event.target.files[0], base = current;
  if (!other || !base) return;
  if (other.size > MAX) { $("r-compare").textContent = "Choose a file of 20 MB or less."; return; }
  const bytes = new Uint8Array(await other.arrayBuffer());
  if (base !== current) return;
  const at = withBytes([base.bytes, bytes], ([a, b]) => engine.ccall("fa_compare", "number",
    ["number", "number", "number", "number"], [a, base.bytes.length, b, bytes.length]));
  $("r-compare").textContent = at < 0 ? "The files are identical."
    : `The files differ at byte ${at} (sizes ${base.bytes.length} and ${bytes.length}).`;
});

// 8) Highlight the clicked navigation link
const links = document.querySelectorAll(".nav-links a");
links.forEach((a) => a.addEventListener("click", () =>
  links.forEach((other) => other.classList.toggle("active", other === a))));

// 9) Feature cards open the matching tool (they ask for a file first if needed)
const targets = ["r-stats", "r-stats", "r-words", "r-diff", "r-visual", "r-export"];
document.querySelectorAll(".feature-card").forEach((card, i) => {
  const open = () => {
    const target = $(targets[i]);
    if (!results.hidden) { target.scrollIntoView({ behavior: "smooth" }); return; }
    pending = target;
    fileInput.click();
  };
  card.style.cursor = "pointer";
  card.tabIndex = 0;
  card.setAttribute("role", "button");
  card.addEventListener("click", open);
  card.addEventListener("keydown", (event) => {
    if (event.key === "Enter" || event.key === " ") { event.preventDefault(); open(); }
  });
});