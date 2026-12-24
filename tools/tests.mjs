import { build } from 'esbuild'
import { fileURLToPath } from 'node:url'
process.chdir(fileURLToPath(new URL('../', import.meta.url)))
const step = await build({
  entryPoints: ['tests/logic.ts'],
  bundle: true,
  platform: 'node',
  target: 'node20',
  format: 'esm',
  write: false,
})
await import('data:text/javascript;base64,' + Buffer.from(step.outputFiles[0].contents).toString('base64'))
