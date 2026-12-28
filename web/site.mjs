// Select the platform's Python 3 command without a shell or npm dependencies.
import { spawnSync } from 'node:child_process'
import { fileURLToPath } from 'node:url'

const python = process.platform === 'win32' ? 'python' : 'python3'
const result = spawnSync(python, ['web/publish.py', ...process.argv.slice(2)], {
  cwd: fileURLToPath(new URL('../', import.meta.url)), stdio: 'inherit'
})
if (result.error) throw result.error
process.exitCode = result.status ?? 1
