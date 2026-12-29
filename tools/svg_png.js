// an SVG drawn to a PNG: node tools/svg_png.js in.svg out.png scale (tools/make_manual.py's diagrams; the app's own typefaces)
const { chromium } = require('playwright'), fs = require('fs'), path = require('path');
(async () => {
  const [, , src, out, scale] = process.argv, svg = fs.readFileSync(src, 'utf8'), [, w, h] = svg.match(/viewBox="0 0 (\d+) (\d+)"/);
  const font = (n, f, wt) => `@font-face{font-family:'${n}';font-weight:${wt};src:url(data:font/ttf;base64,${fs.readFileSync(path.join(__dirname, '../Resources/fonts', f)).toString('base64')})}`;
  const b = await chromium.launch(), p = await b.newPage({ viewport: { width: +w, height: +h }, deviceScaleFactor: +scale });
  await p.setContent(`<style>${font('Atkinson Hyperlegible', 'AtkinsonHyperlegible-Regular.ttf', 400)}${font('Atkinson Hyperlegible', 'AtkinsonHyperlegible-Bold.ttf', 700)}${font('JetBrains Mono', 'JetBrainsMono-Bold.ttf', 700)}body{margin:0}svg{display:block}</style>${svg}`);
  await p.evaluate(() => document.fonts.ready); await p.screenshot({ path: out }); await b.close();
})();
