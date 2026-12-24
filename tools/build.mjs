import { build } from 'esbuild'
import { mkdir, readFile, writeFile } from 'node:fs/promises'
import { fileURLToPath } from 'node:url'
import { dirname, join, resolve } from 'node:path'

const root = fileURLToPath(new URL('../', import.meta.url))
process.chdir(root)
const config = {
  bundle: true,
  platform: 'browser',
  format: 'iife',
  target: ['chrome111', 'safari16.4', 'firefox115'],
  minify: true,
  legalComments: 'inline',
  charset: 'utf8',
  write: false,
  loader: {
    '.png': 'dataurl',
    '.jpg': 'dataurl',
    '.webp': 'dataurl',
    '.woff2': 'dataurl',
    '.glsl': 'text',
    '.txt': 'text',
  },
  define: { __BUILD_DATE__: JSON.stringify(new Date().toISOString().slice(0, 10)) },
}
const [app, style, page] = await Promise.all([
  build({ ...config, entryPoints: ['src/main.ts'] }),
  build({ ...config, entryPoints: ['src/ui/game.css'] }),
  readFile('src/index.html', 'utf8'),
])
const js = app.outputFiles[0].text.replaceAll(/<\/script/gi, '<\\/script')
const html = page.replace('/*STYLE*/', () => style.outputFiles[0].text).replace('/*GAME*/', () => js)
if (html.includes('/*GAME*/') || !html.includes('<canvas')) throw Error('页面不完整')
const dest = process.argv[2] ? resolve(root, process.argv[2]) : join(root, '花火人间.html')
await mkdir(dirname(dest), { recursive: true })
await writeFile(dest, html)
console.log(`生成离线游戏 ${dest}  ${(Buffer.byteLength(html) / 1048576).toFixed(2)} MiB`)
