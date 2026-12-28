import { exec, toast } from '../../kernelsu.js'

import { whichCurrentPage } from '../navbar.js'
import { getStrings } from '../pageLoader.js'

async function _getReZygiskState() {
  let stateCmd = await exec('/system/bin/cat /data/adb/rezygisk/state.json')
  if (stateCmd.errno !== 0) {
    toast('Error getting state of AshZygisk!')

    return;
  }

  try {
    const ReZygiskState = JSON.parse(stateCmd.stdout)
    return ReZygiskState
  } catch {
    return null;
  }
}

const MODULE_ID_REGEX = /^[a-zA-Z][a-zA-Z0-9._-]+$/

function _escapeHtml(text) {
  return String(text)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;')
}

/* INFO: Returns a map of module id -> name. Only ids that are valid module ids reach the shell. */
async function _getModuleNames(modules) {
  const ids = modules.map((mod) => mod.id).filter((id) => MODULE_ID_REGEX.test(id))
  if (ids.length === 0) return {}

  const fullCommand = ids.map((id) => {
    const propPath = `/data/adb/modules/${id}/module.prop`

    return `printf '%s\\t%s\\n' '${id}' "$(/system/bin/grep -m 1 '^name=' '${propPath}' 2>/dev/null | /system/bin/cut -d '=' -f 2-)"`
  }).join(' ; ')

  const result = await exec(fullCommand)
  if (result.errno !== 0) {
    toast('Failed to retrieve module names')

    return {}
  }

  const names = {}
  result.stdout.split('\n').forEach((line) => {
    const tab = line.indexOf('\t')
    if (tab === -1) return

    const id = line.slice(0, tab)
    const name = line.slice(tab + 1).trim()
    if (name) names[id] = name
  })

  return names
}

async function _updateDynamicElement() {
  const ReZygiskState = await _getReZygiskState()
  const all_modules = []
  const strings = await getStrings(whichCurrentPage())

  if (ReZygiskState && ReZygiskState.rezygiskd) Object.keys(ReZygiskState.rezygiskd).forEach((daemon_bit) => {
    const daemon = ReZygiskState.rezygiskd[daemon_bit]

    if (daemon.modules && daemon.modules.length > 0) {
      daemon.modules.forEach((module_id) => {
        const module = all_modules.find((mod) => mod.id === module_id)
        if (module) {
          module.bitsUsed.push(daemon_bit)
        } else {
          all_modules.push({
            id: module_id,
            name: null,
            bitsUsed: [ daemon_bit ]
          })
        }
      })
    }
  })

  if (all_modules.length !== 0) {
    const modules_list = document.getElementById('modules_list')
    modules_list.innerHTML = `
      <div id="modules_list_not_avaliable" class="not_avaliable">
        ${strings.notAvaliable}
      </div>
    `
    document.getElementById('modules_list_not_avaliable').style.display = 'none'

    const module_names = await _getModuleNames(all_modules)
    all_modules.forEach((module) => module.name = module_names[module.id] || module.id)

    all_modules.forEach((module) => {
      modules_list.innerHTML +=
        `<div class="dim card" style="padding: 25px 15px; cursor: pointer;">
          <div class="dimc" style="font-size: 1.1em;">${_escapeHtml(module.name)}</div>
          <div class="dimc desc" style="font-size: 0.9em; margin-top: 3px; white-space: nowrap; align-items: center; display: flex;">
            <div class="dimc arch_desc">${strings.arch}</div>
            <div class="dimc" style="margin-left: 5px;">${_escapeHtml(module.bitsUsed.join(' / '))}</div>
          </div>
        </div>`
    })
  }
}

export async function loadOnce() {

}

export async function loadOnceView() {
  _updateDynamicElement()
}

export async function onceViewAfterUpdate() {
  _updateDynamicElement()
}

export async function load() {

}
