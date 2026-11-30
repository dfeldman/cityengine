/** GTB dialogue: speaker looks, blocking/ride lines with a held rider, and the DialogueTree walker. */
import type { DialogueLine, DialogueTree, GtbState, GtbUi, GtbWorld, NpcDef, NpcId, Speaker, SpeakerLook } from '../api.ts'

const FIXED: Record<string, SpeakerLook> = {
  jm: { name: 'JM', colour: '#e8e8e8', emoji: '🚲' },
  narrator: { name: '', colour: '#cccccc', emoji: '📖' },
  stranger: { name: 'Passer-by', colour: '#bbbbbb', emoji: '🗣️' },
}

export interface Dialogue {
  look(who: Speaker | string): SpeakerLook
  /** a dialogue line; block mode holds the rider. `abort` rejects/ends it early (mission aborted) */
  line(l: DialogueLine, abort?: Promise<never>): Promise<number>
  say(who: Speaker, text: string, abort?: Promise<never>): Promise<void>
  radio(who: Speaker, text: string, abort?: Promise<never>): Promise<void>
  choose(who: Speaker, text: string, options: string[], abort?: Promise<never>): Promise<number>
  talk(tree: DialogueTree, npc?: NpcId, abort?: Promise<never>): Promise<string>
  /** force the rider free (abort) */
  release(): void
  /** a blocking interaction (menu, dialogue) is running */
  holding(): boolean
}

export interface DialogueHooks {
  /** money change from a choice (counts earnings) */
  money(delta: number): void
  rel(npc: NpcId, delta: number): void
  /** a blocking dialogue begins (with its first speaker) or ends (null): the cutscene camera (core/cinema.ts) */
  cinema?(who: Speaker | string | null): void
}

export function createDialogue(world: GtbWorld, ui: GtbUi, state: GtbState, npcs: Record<string, NpcDef>, hooks: DialogueHooks): Dialogue {
  let holds = 0
  /** who the blocking dialogue about to hold the rider is with (set by say/choose/talk before they hold) */
  let scene: Speaker | string | null = null
  const hold = (): void => { if (holds++ === 0) { world.hold(true); hooks.cinema?.(scene ?? 'narrator') } scene = null }
  const unhold = (): void => { if (holds > 0 && --holds === 0) { world.hold(false); hooks.cinema?.(null) } }

  function look(who: Speaker | string): SpeakerLook {
    const f = FIXED[who]
    if (f) return f
    const n = npcs[who]
    return n ? { name: n.name, colour: n.colour, emoji: n.emoji } : { name: String(who), colour: '#bbbbbb', emoji: '🙂' }
  }

  async function line(l: DialogueLine, abort?: Promise<never>): Promise<number> {
    const block = (l.mode ?? 'block') === 'block'
    if (block) hold()
    try {
      const p = ui.line(l)
      return await (abort ? Promise.race([p, abort]) : p)
    } finally { if (block) unhold() }
  }

  /** anyone who has spoken to the player is in the phone's contacts */
  const meet = (who: Speaker | string): void => { if (npcs[who]) state.flags[`met_${who}`] = true }
  /**
   * lines left that are presumed to be on the phone: set by any line that mentions one (📱, 📞, "calling", "on speaker"),
   * so the cutscene camera does not stand a caller in the shot (core/engine.ts cineDialogue: 'phone:<who>')
   */
  let phoneLines = 0
  const PHONE_LINES = 4
  const sceneOf = (who: Speaker, text: string): string => {
    if (/📱|📞|on speaker|\bon the phone\b|^\(?(?:jm|zoé|zoe|gérard|gerard)?\s*calling\.?\)?$/i.test(text)) phoneLines = PHONE_LINES
    else if (phoneLines > 0) phoneLines--
    return phoneLines > 0 ? `phone:${who}` : who
  }
  const say = async (who: Speaker, text: string, abort?: Promise<never>): Promise<void> => { meet(who); scene = sceneOf(who, text); await line({ who: look(who), text }, abort) }
  const radio = async (who: Speaker, text: string, abort?: Promise<never>): Promise<void> => { meet(who); await line({ who: look(who), text, mode: 'ride' }, abort) }
  const choose = (who: Speaker, text: string, options: string[], abort?: Promise<never>): Promise<number> => { meet(who); scene = sceneOf(who, text); return line({ who: look(who), text, choices: options }, abort) }

  const applySet = (set?: Record<string, number | boolean | string>): void => { if (set) Object.assign(state.flags, set) }

  async function talk(tree: DialogueTree, npc?: NpcId, abort?: Promise<never>): Promise<string> {
    const byId = new Map(tree.nodes.map(n => [n.id, n]))
    let id: string | undefined = tree.start
    let result = ''
    let guard = 0
    // the scene is with the tree's NPC, else its first speaker who isn't JM or the narrator
    scene = npc ?? tree.nodes.find(n => n.who !== 'jm' && n.who !== 'narrator')?.who ?? byId.get(tree.start)?.who ?? null
    hold()
    try {
      while (id && guard++ < 200) {
        const node = byId.get(id)
        if (!node) { console.warn('gtb: dialogue node missing', id); break }
        const text = typeof node.text === 'function' ? node.text(state) : node.text
        applySet(node.set)
        meet(node.who)
        const choices = (node.choices ?? []).filter(c => !c.if || c.if(state))
        if (!choices.length) {
          await line({ who: look(node.who), text }, abort)
          result = node.result ?? result
          id = node.next
          continue
        }
        const i = await line({ who: look(node.who), text, choices: choices.map(c => c.money && c.money < 0 && !c.text.includes('€') ? `${c.text} (€${-c.money})` : c.text) }, abort)
        const c = choices[Math.max(0, Math.min(choices.length - 1, i))]
        if (c.money && c.money < 0 && state.money + c.money < 0) {
          await line({ who: look('narrator'), text: `You can't afford that (€${-c.money}). You have €${state.money}.` }, abort)
          continue   // ask the same node again
        }
        if (c.money) hooks.money(c.money)
        applySet(c.set)
        const relNpc = npc ?? (npcs[node.who] ? node.who as NpcId : undefined)
        if (c.rel && relNpc) hooks.rel(relNpc, c.rel)
        result = c.result ?? node.result ?? result
        id = c.next
      }
    } finally { unhold() }
    return result
  }

  function release(): void { if (holds > 0) { holds = 0; world.hold(false); hooks.cinema?.(null) } ui.closeDialogue() }

  return { look, line, say, radio, choose, talk, release, holding: () => holds > 0 }
}
