/**
 * The nine story NPCs of Grand Theft Bicycle (docs/GTB.md): looks, voices, hub conversations, texts, phone lines.
 *
 * hub(s) builds a fresh DialogueTree from the state each time: the start node is picked by story progress, and
 * choices nudge relationship (rel), set flags, and now and then cost or give money. Flags this file owns are
 * prefixed with the NPC id (gerard_lent_money, doc_disclaimer_read …). Node ids are unique within a tree.
 *
 * Voices: Gérard needy & warm; Brigitte threatens only in cheese; Lenteur rhymes the traffic code; Zoé is
 * lowercase; PAX is a TED talk; the Mime is *stage directions only*; Josette is sweet and terrifying; Kevin
 * mispronounces everything; Doc's disclaimers are longer than his offers.
 */
import type { DialogueNode, DialogueTree, GtbState, NpcDef, NpcId, SpeakerLook } from '../api.ts'

// ------------------------------------------------------------------------------------------------ helpers

/** story missions passed, 0..10 (the highest storyN in s.done) */
export function storyStage(s: GtbState): number {
  let n = 0
  for (let i = 1; i <= 10; i++) if (s.done.includes('story' + i)) n = i
  return n
}
const done = (s: GtbState, n: number) => s.done.includes('story' + n)
const rel = (s: GtbState, id: NpcId) => s.rel[id] ?? 0
const flag = (s: GtbState, f: string) => !!s.flags[f]
const fancyBike = (s: GtbState) => /gold|carbon|pro|velib/i.test(s.bike)
const tree = (start: string, nodes: DialogueNode[]): DialogueTree => ({ start, nodes })

// ------------------------------------------------------------------------------------------------ Tonton Gérard

const gerard: NpcDef = {
  id: 'gerard',
  name: 'Tonton Gérard',
  role: 'your uncle (owes everyone)',
  colour: '#e8a33d',
  emoji: '🥖',
  voice: "Needy, warm, wildly over-optimistic. Phones constantly with invitations. Owes money to everyone in the " +
    "Marais and says so cheerfully. Calls JM 'neveu' and 'my little derailleur'. Every disaster is 'a small " +
    "opportunity'. Pronounces business plans like poetry.",
  home: 'gerardShop',
  hub(s) {
    const st = storyStage(s)
    const start = st === 0 ? 'g0' : st >= 10 ? 'g10' : st >= 9 ? 'g9' : st >= 6 ? 'g6' : flag(s, 'gerard_lent_money') ? 'gLent' : 'g1'
    return tree(start, [
      // --- before the story really starts
      { id: 'g0', who: 'gerard', text: "NEVEU! My little derailleur! Seven years in Belgium and you come back looking like a gravel road! Come in, come in, mind the bucket, the roof is having a small moment.",
        choices: [
          { text: "Hello, Tonton. The shop looks... the same.", next: 'g0a', rel: 2 },
          { text: "Is that bucket catching rain or a business plan?", next: 'g0b', rel: -1 },
        ] },
      { id: 'g0a', who: 'gerard', text: "The same! Yes! Consistency, neveu. The banks call it 'stagnation'. I call it 'heritage'. Now, about the little debt...", next: 'g0c' },
      { id: 'g0b', who: 'gerard', text: "Ha! The calves came back, and the mouth came back too. Both bigger. Now, about the little debt...", next: 'g0c' },
      { id: 'g0c', who: 'jm', text: "C'est la vie.", next: 'g0d' },
      { id: 'g0d', who: 'gerard', text: "C'est la vie! Exactly what your mother said when you were banned. Go, go, see the city, then come back and we talk numbers. Small numbers. Mostly.", result: 'bye' },

      // --- the early game: the loan
      { id: 'g1', who: 'gerard', text: (x) => x.stats.bikesStolen > 5
          ? "Neveu, " + x.stats.bikesStolen + " bikes! The neighbours whisper. I tell them you are 'in logistics'. Listen, small question, purely theoretical: do you have twenty euros?"
          : "Neveu! Business is booming. Well, it is making a noise. Like a boom, but smaller, and sadder. Do you have twenty euros? Just until Thursday. A Thursday.",
        choices: [
          { text: "Here. Twenty euros. Don't spend it on a business plan.", next: 'g1yes', money: -20, rel: 8, set: { gerard_lent_money: true } },
          { text: "Which Thursday, Tonton?", next: 'g1which' },
          { text: "I came back from Belgium with one bike and your debt. You do the maths.", next: 'g1no', rel: -4 },
        ] },
      { id: 'g1yes', who: 'gerard', text: "You are a saint. A saint with calves. I will repay you with interest, and the interest will be my love. Also the money. Later. Possibly.", result: 'lent' },
      { id: 'g1which', who: 'gerard', text: "A good one. A Thursday with sun. Thursdays have been unlucky for me since 1994, but statistically one of them must turn.",
        choices: [
          { text: "Fine. Twenty. For the statistics.", next: 'g1yes', money: -20, rel: 6, set: { gerard_lent_money: true } },
          { text: "Ask me again on a sunny Thursday.", next: 'g1no', rel: -1 },
        ] },
      { id: 'g1no', who: 'gerard', text: "No no, of course, I understand. I will simply eat the bread of sadness. The day-old baguette. It's fine. It's crunchy. Like my heart.", result: 'refused' },

      { id: 'gLent', who: 'gerard', text: (x) => "Neveu! Don't think I've forgotten the twenty euros. I think about it every day. Fondly." +
          (x.money < 20 ? " You look poor. Poorer than me. That is an achievement, bravo." : " I invested it. In a lottery ticket. It is a long-term investment."),
        choices: [
          { text: "So... about repaying me?", next: 'gLent2', rel: -1 },
          { text: "Keep it, Tonton. Buy a croissant.", next: 'gLent3', rel: 6, set: { gerard_forgiven: true } },
          { text: "Could you lend me twenty?", next: 'gLent4' },
        ] },
      { id: 'gLent2', who: 'gerard', text: "Repaying! Neveu! Between family? Money is a river. It flows. Currently it flows toward the boulangerie. Come, we follow the river.", result: 'bye' },
      { id: 'gLent3', who: 'gerard', text: "A croissant! With YOUR twenty euros! I'll buy a croissant and name it after you. Jean-Michel the Croissant. Golden. Flaky. A bit smug.", result: 'bye' },
      { id: 'gLent4', who: 'gerard', text: "Ha! HA! Oh, neveu. My little derailleur. You make jokes now. Belgium was good for you.", result: 'bye' },

      // --- after Disruption: the Bicycle Prohibition Act
      { id: 'g6', who: 'gerard', text: "They want to BAN BICYCLES? Neveu, I have four hundred inner tubes in the basement! What do I do with four hundred inner tubes? Sell them as very sad hula hoops?",
        choices: [
          { text: "We're going to stop PAX, Tonton.", next: 'g6a', rel: 5 },
          { text: "Pivot to scooters. Synergy.", next: 'g6b', rel: -6 },
          { text: "Is this a good moment to mention my twenty euros?", next: 'g6c', if: (x) => flag(x, 'gerard_lent_money') && !flag(x, 'gerard_forgiven') },
        ] },
      { id: 'g6a', who: 'gerard', text: "Stop him! Yes! Like your father stopped the Peugeot dealership. By being very loud outside it for nine years. I'll make sandwiches.", result: 'bye' },
      { id: 'g6b', who: 'gerard', text: "Never say that word in this shop. The last man who said 'synergy' in here left with a pump in a place pumps are not designed for. Figuratively. Mostly.", result: 'bye' },
      { id: 'g6c', who: 'gerard', text: "Neveu, the Republic is in danger and you talk about twenty euros? ...Twenty-three now, with the interest I am paying you in spirit.", result: 'bye' },

      { id: 'g9', who: 'gerard', text: "Critical Mass, neveu! Ten thousand bicycles past my shop! I sold eleven bells and a pump! It is my best day since the Mitterrand years!",
        choices: [
          { text: "Proud of you, Tonton.", next: 'g9a', rel: 5 },
          { text: "Eleven bells. So you can pay me back?", next: 'g9b', if: (x) => flag(x, 'gerard_lent_money') && !flag(x, 'gerard_forgiven') },
          { text: "Did you charge them for the bells?", next: 'g9c' },
        ] },
      { id: 'g9a', who: 'gerard', text: "Proud of ME? It was YOU, on the front, calves like two Christmas hams. I cried. Twice. Once on purpose.", result: 'bye' },
      { id: 'g9b', who: 'gerard', text: "I spent it on a celebratory lunch. To which you are invited! Bring your wallet, it is a bit expensive.", result: 'bye' },
      { id: 'g9c', who: 'gerard', text: "Charge them? ...Ah. Merde. That is why there is no money in the till.", result: 'bye' },

      { id: 'g10', who: 'gerard', text: (x) => "Neveu! The act is dead! Bicycles forever! I have a new business plan: 'Gérard Pièces & Rêves & Victoire'. " +
          (fancyBike(x) ? "And look at that bike. Is that legally yours? Don't answer." : "I painted the sign myself. The paint is from a bike you... borrowed."),
        choices: [
          { text: "C'est la vie, Tonton. A good one, for once.", next: 'g10a', rel: 4 },
          { text: "Let's go to the boulangerie.", next: 'g10b', rel: 10, set: { gerard_boulangerie: true } },
        ] },
      { id: 'g10a', who: 'gerard', text: "For once! Ha! Now, this victory... it calls for twenty euros. I'll pay you back. A Thursday.", result: 'bye' },
      { id: 'g10b', who: 'gerard', text: "YOU asked ME? To the BOULANGERIE? Neveu, this is the best day of my life. Hold my apron. No. Hold my apron. I'm crying into it.", result: 'boulangerie' },
    ])
  },
  texts: [
    "neveu. NEVEU. are you up. let's go to the boulangerie",
    "neveu",
    "neveu??",
    "it has been 4 minutes. are you dead or riding",
    "I made a coffee for you. you did not come. I drank both. now I can see sounds",
    "pétanque this afternoon? Raymond's cousin is out of prison, he is very good at aiming",
    "small question: what is the legal penalty for a cheque that is more of a hope than a cheque",
    "lunch? I know a place. it is my place. bring bread",
    "remember the €20? I do. every day. like a little poem",
    "I am outside the boulangerie. alone. like a croissant with no coffee",
    "a man came in to buy a bell!! a real customer!! he wanted directions",
    "the bank called. I told them you are my financial advisor. if they phone, be confident",
    "neveu do you know how to fix a roof with inner tubes. asking for the roof",
    "I love you my little derailleur. also can you pick up milk",
  ],
  phoneLines: [
    "Neveu! You called! Let's go to the boulangerie! The one with the angry lady. She loves me secretly.",
    "Pétanque, neveu! Under the plane trees, like men! Bring the boules. I sold mine. To Raymond. He won't give them back.",
    "A three-hour lunch, neveu. Starter, main, cheese, dessert, a little nap, a second cheese. Today. Now. Come.",
    "You call your uncle for nothing? Just to hear my voice? ...I'm moved. Also, do you want to watch the Tour on my little TV? It's in black and white but the yellow jersey is still a bit yellow.",
    "Neveu! I found a café that still lets you pay 'next time'! It is like heaven but with ashtrays. Come!",
    "Do you want to go look at bikes we cannot afford? It's free! Like a museum, but they chase you out.",
    "Let's go to the Marché des Enfants Rouges! We don't buy anything, we just smell the cheese and feel rich.",
  ],
}

// ------------------------------------------------------------------------------------------------ Madame Brigitte Fromage

const brigitte: NpcDef = {
  id: 'brigitte',
  name: 'Madame Brigitte Fromage',
  role: "the Vélib' black market",
  colour: '#f2d16b',
  emoji: '🧀',
  voice: "Aristocratic, icily polite, never raises her voice. Every threat is a cheese metaphor; she never threatens " +
    "any other way. Calls JM 'Monsieur Pédale'. Speaks of her business as 'affinage'. Treats bruised cheese as a " +
    "moral failing.",
  home: 'fromagerie',
  hub(s) {
    const st = storyStage(s)
    const start = st < 3 ? 'b0' : st >= 10 ? 'b10' : st >= 8 ? 'b8' : s.stats.missionsFailed > 3 ? 'bFail' : 'b3'
    return tree(start, [
      { id: 'b0', who: 'brigitte', text: "Monsieur Pédale. You may enter. Wipe your tyres. In this shop, some men age like Comté. Others like milk. We shall see which you are.",
        choices: [
          { text: "I'm more of a Roquefort. Strong, misunderstood.", next: 'b0a', rel: 3 },
          { text: "I'm here for work, Madame.", next: 'b0b', rel: 1 },
          { text: "Is that a threat or a tasting note?", next: 'b0c', rel: -2 },
        ] },
      { id: 'b0a', who: 'brigitte', text: "Roquefort is made in a cave by patient men. You are made in Belgium by impatient ones. Charming, nonetheless.", result: 'bye' },
      { id: 'b0b', who: 'brigitte', text: "Good. Work is like a Brie, Monsieur Pédale: if you leave it out too long, everyone notices.", result: 'bye' },
      { id: 'b0c', who: 'brigitte', text: "In my house there is no difference. Run along before you curdle.", result: 'bye' },

      { id: 'b3', who: 'brigitte', text: (x) => "Monsieur Pédale. The Époisses arrived unbruised. You have soft hands for a thief." +
          (x.stats.bikesStolen > 10 ? " And " + x.stats.bikesStolen + " bicycles. My inventory thanks you." : ""),
        choices: [
          { text: "I'd like a raise.", next: 'b3raise' },
          { text: "Do you have anything for me, Madame?", next: 'b3job', rel: 2 },
          { text: "Can I taste the Comté?", next: 'b3taste', rel: 1 },
        ] },
      { id: 'b3raise', who: 'brigitte', text: "A raise. How bold. Do you know what happens to a cheese that asks to be moved to a warmer shelf, Monsieur Pédale? It runs. Briefly. Then it is thrown away.",
        choices: [
          { text: "...Understood. No raise.", next: 'b3ok', rel: 2 },
          { text: "I'll take my chances on the warm shelf.", next: 'b3warm', rel: -5, money: 30, set: { brigitte_raise: true } },
        ] },
      { id: 'b3ok', who: 'brigitte', text: "Excellent. A man who knows his temperature. You may keep both your wheels.", result: 'bye' },
      { id: 'b3warm', who: 'brigitte', text: "Thirty euros. Take it. And remember: a Camembert that gets ideas is a Camembert that gets a box. A small, round, final box.", result: 'raise' },
      { id: 'b3job', who: 'brigitte', text: "Always, Monsieur Pédale. There is a man in the 7th with a carbon bicycle and an unpaid debt. He is a Mimolette: hard on the outside, and I intend to find out about the inside. Keep your eyes open.", result: 'bye' },
      { id: 'b3taste', who: 'brigitte', text: "Eighteen months. Nutty. Firm. It has never once disappointed me. Unlike several men who are now… grated. Enjoy.", result: 'bye' },

      { id: 'bFail', who: 'brigitte', text: (x) => "Monsieur Pédale. " + x.stats.missionsFailed + " failures. Failure has a smell. It is the smell of a Munster left in a hot car. I can smell it from here.",
        choices: [
          { text: "I'll do better, Madame.", next: 'bFail1', rel: 2 },
          { text: "Munster is delicious, actually.", next: 'bFail2', rel: -3 },
        ] },
      { id: 'bFail1', who: 'brigitte', text: "Do. I would hate to have to… melt you down for fondue. Figuratively. I am a businesswoman, not a savage.", result: 'bye' },
      { id: 'bFail2', who: 'brigitte', text: "To those raised in barns, yes. Leave. Gently. Like a soufflé that knows it is being watched.", result: 'bye' },

      { id: 'b8', who: 'brigitte', text: (x) => /gold/i.test(x.bike)
          ? "You came here ON the Golden Vélib'? In daylight? Monsieur Pédale, that is like walking into a gendarmerie wearing a Reblochon as a hat."
          : "The Golden Vélib'. Fifty years I wanted it. Now it sits in my cellar between the Beaufort and the Salers. I have never been happier. I almost smiled. Don't tell anyone.",
        choices: [
          { text: "You're welcome, Madame.", next: 'b8a', rel: 4 },
          { text: "My cut, please.", next: 'b8b', money: 100, set: { brigitte_paid_heist: true }, if: (x) => !flag(x, 'brigitte_paid_heist') },
          { text: "Josette did most of it, honestly.", next: 'b8c', rel: 2 },
        ] },
      { id: 'b8a', who: 'brigitte', text: "I am not in the habit of saying thank you. It ruins the rind. But you may consider yourself… ripening nicely.", result: 'bye' },
      { id: 'b8b', who: 'brigitte', text: "One hundred euros. Count it. Then never mention it, or you will learn how a Cantal feels when the wire goes through it.", result: 'paid' },
      { id: 'b8c', who: 'brigitte', text: "Josette. Yes. In 1968 she stole my bicycle, my fiancé's bicycle and the bicycle of the gendarme who came to ask about it. I have respected her ever since. Like a very old Mimolette.", result: 'bye' },

      { id: 'b10', who: 'brigitte', text: "Bicycles saved. Scooters humiliated. The Vélib' market is… back in season. You did well, Monsieur Pédale. You aged like Comté after all.",
        choices: [
          { text: "Was that a compliment?", next: 'b10a', rel: 3 },
          { text: "Thirty-six months?", next: 'b10b', rel: 5 },
        ] },
      { id: 'b10a', who: 'brigitte', text: "It was the closest I come. Do not ask for another. The last man who did is now a fondue set's longest-serving resident.", result: 'bye' },
      { id: 'b10b', who: 'brigitte', text: "Don't push it. Twenty-four. You are still a little chalky in the middle.", result: 'bye' },
    ])
  },
  texts: [
    "Monsieur Pédale. A Vélib' is unattended on Rue du Bac. It looks lonely. Be its friend.",
    "Reminder: cheese is never late. Neither are my associates. Neither are their consequences.",
    "The Époisses asked after you. It is very forward, that cheese.",
    "A man tried to undercut my Vélib' prices today. He is now 'grated'. I mean he left. Grated.",
    "Your uncle owes me €340. I do not hold it against you. Yet. Cheese takes time.",
    "Did you brake hard on Boulevard Saint-Germain? I heard a Brie scream.",
    "Some men are a Comté. Some are a Babybel: wax on the outside, nothing inside. Be Comté today.",
    "Delivery tonight. Do not be a Gouda. Be gone-da. I am told this is a joke. I do not care for it.",
    "Monsieur Pédale. You did not reply. A Camembert that does not reply is a Camembert going off.",
    "The shop is closed Mondays. The business is not.",
    "I have a Saint-Nectaire older than your career. It has also been banned from the Tour.",
    "Fresh Vélib's in from Montparnasse. Firm, young, slightly unlocked.",
  ],
  phoneLines: [
    "Monsieur Pédale. I have nothing for you. Silence is a cheese too. Enjoy it.",
    "You call without business? Calls are like a Brie, Monsieur Pédale: best short, and never left running.",
    "I am in the cave turning the wheels. Of cheese. Call later, or call never. Both age well.",
    "I am busy with a Beaufort that has been very disloyal. Goodbye.",
    "No work today. Go ride. Stay firm. Do not sweat; it ruins the rind.",
    "If this is about your uncle's debt, the answer is a Roquefort: blue, and getting worse.",
  ],
}

// ------------------------------------------------------------------------------------------------ Inspecteur Lenteur

const lenteur: NpcDef = {
  id: 'lenteur',
  name: 'Inspecteur Hugo Lenteur',
  role: 'Brigade Anti-Cycliste (corrupt)',
  colour: '#3b5bdb',
  emoji: '🚨',
  voice: "Pompous, slow, smug, sure he is a great poet. Breaks into terrible rhyming couplets from the traffic code. " +
    "Obsessed with bells: a bike without a bell is 'anarchy'. Blackmails JM into favours and calls bribes " +
    "'voluntary contributions to the bell fund'. Writes tickets as a hobby, including to himself.",
  home: 'commissariat',
  hub(s) {
    const st = storyStage(s)
    const bell = s.items.includes('bell')
    const start = s.stars > 0 ? 'lHot' : st < 4 ? 'l0' : !bell ? 'lNoBell' : st >= 10 ? 'l10' : st >= 6 ? 'l6' : 'l4'
    return tree(start, [
      { id: 'l0', who: 'lenteur', text: "Halt, citizen. Inspecteur Lenteur, Brigade Anti-Cycliste. Article R.313-33: 'A bicycle that cannot chime, commits a silent crime.' I wrote that. I am also the judge of that.",
        choices: [
          { text: "Beautiful, Inspecteur. Moving.", next: 'l0a', rel: 5 },
          { text: "That isn't in the Code de la Route.", next: 'l0b', rel: -4 },
        ] },
      { id: 'l0a', who: 'lenteur', text: "You have taste. Rare in a cyclist. I may only fine you half. That is to say: the full amount, but with feeling.", result: 'bye' },
      { id: 'l0b', who: 'lenteur', text: "It is in MY code de la route. Which is a notebook. Which is binding. Move along, before I rhyme you into a cell.", result: 'bye' },

      { id: 'lHot', who: 'lenteur', text: (x) => "Pédale. You have " + x.stars + " star" + (x.stars > 1 ? 's' : '') + " of heat on you and you come to ME? 'He rode to the station, all sweaty and hot / and asked a policeman: am I busted, or not?'",
        choices: [
          { text: "A voluntary contribution to the bell fund? (€50)", next: 'lBribe', money: -50, rel: 6, result: 'bribe', set: { lenteur_bribed: true } },
          { text: "I'm just here for the poetry.", next: 'lHot2', rel: 1 },
          { text: "You'll never catch me on that Segway.", next: 'lHot3', rel: -5 },
        ] },
      { id: 'lBribe', who: 'lenteur', text: "How generous. The bell fund thanks you. 'The money is given, the matter is through / the bell fund grows larger, and so do my shoes.' I need new shoes.", result: 'bribe' },
      { id: 'lHot2', who: 'lenteur', text: "Then hear this one: 'Run, little cyclist, run while you can / my Segway does twelve, which is faster than... than... a man.' Still working on it. Go.", result: 'bye' },
      { id: 'lHot3', who: 'lenteur', text: "The Segway is a precision instrument, Pédale. It goes exactly where it wants. Which is sometimes into the Seine. But with dignity.", result: 'bye' },

      { id: 'lNoBell', who: 'lenteur', text: (x) => "WHAT is this. No bell? Pédale, a bicycle without a bell is ANARCHY. It is a baguette without a crust. A Republic without paperwork." +
          (x.stats.timesBusted > 2 ? " And busted " + x.stats.timesBusted + " times! You are a repeat anarchist!" : ""),
        choices: [
          { text: "I'll buy one at Bell-Nation, Inspecteur.", next: 'lNoBell1', rel: 3 },
          { text: "Ding ding. (I say it with my mouth.)", next: 'lNoBell2', rel: -2 },
          { text: "Fine me, then.", next: 'lNoBell3', money: -15, rel: 2 },
        ] },
      { id: 'lNoBell1', who: 'lenteur', text: "'A bell on the bars is a light in the dark / it says I am coming, and also: remark.' Remark on what? That's the poetry. It leaves you wanting.", result: 'bye' },
      { id: 'lNoBell2', who: 'lenteur', text: "A mouth is not an approved signalling device. I have tried. For three years. My wife left.", result: 'bye' },
      { id: 'lNoBell3', who: 'lenteur', text: "Fifteen euros. VERBALISÉ. I have written the ticket in alexandrines. It is the best thing you will ever pay for.", result: 'fined' },

      { id: 'l4', who: 'lenteur', text: (x) => "Pédale. You have a bell now. I hear it in my dreams. Sometimes I wake and ring my own, just to be sure the world is still orderly." +
          (x.stats.bellsRung > 100 ? " You have rung it " + x.stats.bellsRung + " times. That is almost too much order. Almost." : ""),
        choices: [
          { text: "Any more 'favours', Inspecteur?", next: 'l4fav' },
          { text: "Read me a poem.", next: 'l4poem', rel: 4 },
          { text: "You're corrupt, you know.", next: 'l4cor', rel: -3 },
        ] },
      { id: 'l4fav', who: 'lenteur', text: "Always. Cars park in the bike lanes and I am too dignified to approach them. You ring. I watch. The State is grateful. The State is me.", result: 'bye' },
      { id: 'l4poem', who: 'lenteur', text: "'Oh lane of the bicycle, painted so green / why is a van always parked in between? / I fine not the van, for the van is too large / I fine the small cyclist. I'm in charge.' ...I weep every time.", result: 'bye' },
      { id: 'l4cor', who: 'lenteur', text: "Corrupt is a strong word. I prefer 'flexible in rhyme and in law'. Like the great poets. Who were also, often, fined.", result: 'bye' },

      { id: 'l6', who: 'lenteur', text: "Pédale. Trottinette.ai has given the Brigade forty Segways and a karaoke machine. I have doubts. Not many. But they rhyme: 'a gift from a scooter is not truly free / and the scooters are parked on the pavement. On ME.'",
        choices: [
          { text: "Help us stop the Prohibition Act.", next: 'l6a', rel: 3, set: { lenteur_doubts: true } },
          { text: "Enjoy the karaoke, Inspecteur.", next: 'l6b', rel: -1 },
        ] },
      { id: 'l6a', who: 'lenteur', text: "Officially: no. Unofficially: if there were no more bicycles, whom would I fine? I would have to fine… scooters. They have no bells either. It would be anarchy squared.", result: 'bye' },
      { id: 'l6b', who: 'lenteur', text: "I sang 'Ne me quitte pas' to a Segway. It left anyway. On its own. Sixty metres. Then fell over. Like my career.", result: 'bye' },

      { id: 'l10', who: 'lenteur', text: "The act is dead. The bicycle lives. And I, Hugo Lenteur, have been promoted, for 'leadership during the crisis'. I was hiding in a bin. A leaderly bin.",
        choices: [
          { text: "Congratulations, Inspecteur.", next: 'l10a', rel: 4 },
          { text: "One last poem?", next: 'l10b', rel: 6 },
        ] },
      { id: 'l10a', who: 'lenteur', text: "Thank you. As a gesture, I tear up all your tickets. Here. Ah, no, this is my shopping list. Never mind. You remain fined.", result: 'bye' },
      { id: 'l10b', who: 'lenteur', text: "'The scooter is gone and the bell rings again / the city is cyclists, and pigeons, and men / and Lenteur, the poet, who never once fled / except into a bin, but enough has been said.' ...Applause is legal. Barely.", result: 'bye' },
    ])
  },
  texts: [
    "Pédale. 'A red light is red and the green light is green / and you went through the red, which I'm sure I have seen.' Ticket in the post.",
    "Reminder from the Brigade: a bell is not optional. A bell is a lifestyle.",
    "I have written a sonnet about parking. It is fourteen tickets long.",
    "Saw you on Rivoli. 'You rode with no hands and a smile on your face / I fined you for both. That's my favourite case.'",
    "The bell fund is low. The bell fund is always low. Think of the bell fund.",
    "Favour needed. A delivery van in the lane on Rue de Turbigo. Ring at it. Ring at it with contempt.",
    "Article 47 of my notebook: wearing lycra in a museum is anarchy. Avoid the Louvre.",
    "Today I fined a pigeon. It had no bell. I stand by it.",
    "My Segway is in the Seine again. If asked, it is 'on patrol, aquatically'.",
    "'Helmet on head and a light on the back / or Lenteur will follow you, slowly, on track.' Slowly is my brand.",
    "Are you doing anything illegal right now? Do not answer. I am obliged to rhyme about it.",
    "The Préfet liked my haiku. 'Bike lane. Van parked there. / I fine the bike. The van stays. / Autumn in Paris.'",
  ],
  phoneLines: [
    "Lenteur. State your offence. Ah, it's you. 'He called the Inspecteur with nothing to say / the Inspecteur fined him. And then went away.'",
    "I am in a meeting with myself, about me. It's going well. Goodbye.",
    "If this is a confession, speak slowly. I write slowly. It is the whole point of my name.",
    "Pédale, the line is monitored. By me. I'm bored. Tell me a crime.",
    "No favours today. Today I am composing. 'Oh roundabout, round about which I go round…' Hm. Click.",
    "Do you have a bell? Ring it into the phone. ...Good. I sleep better now.",
  ],
}

// ------------------------------------------------------------------------------------------------ Zoé "La Fourche"

const zoe: NpcDef = {
  id: 'zoe',
  name: 'Zoé "La Fourche"',
  role: 'delivery courier, rival',
  colour: '#2fb39a',
  emoji: '🛵',
  voice: "deadpan gen z. all lowercase, no exclamation marks, ever. roasts jm's age ('ok boomer-on-a-bike'), his " +
    "lycra and his 'tour de france lore'. secretly the best rider in paris and secretly fond of him; shows it by " +
    "insulting him slightly less.",
  home: 'zoeSpot',
  hub(s) {
    const st = storyStage(s)
    const start = st < 5 ? 'z0' : st >= 10 ? 'z10' : st >= 9 ? 'z9' : s.flags.zoe_race_won === false ? 'z5lost' : 'z5'
    return tree(start, [
      { id: 'z0', who: 'zoe', text: "oh no. it's the guy from the tour de france. the one who got banned for being smug on a hill. iconic. in a bad way.",
        choices: [
          { text: "It was a descent, actually.", next: 'z0a', rel: 1 },
          { text: "And you are?", next: 'z0b' },
          { text: "Want an autograph?", next: 'z0c', rel: -2 },
        ] },
      { id: 'z0a', who: 'zoe', text: "wow. the precision. the lore. you should do a podcast. nobody would listen but you'd love it.", result: 'bye' },
      { id: 'z0b', who: 'zoe', text: "zoé. people call me la fourche. because i stick it in you on the corners. that's a cycling thing, not a threat. ok it's a bit of a threat.", result: 'bye' },
      { id: 'z0c', who: 'zoe', text: "sure. sign it 'from a man whose knees are older than tiktok'.", result: 'bye' },

      { id: 'z5', who: 'zoe', text: (x) => "you beat me. i'm processing it. like a deep fryer. " + (x.stats.metres > 50000 ? "you've ridden like " + Math.round(x.stats.metres / 1000) + " km. touch grass. on a bike." : "anyway. respect, i guess. ew."),
        choices: [
          { text: "I'm just built different.", next: 'z5a', rel: -1 },
          { text: "You were fast. Really.", next: 'z5b', rel: 5 },
          { text: "Rematch?", next: 'z5c', rel: 2 },
        ] },
      { id: 'z5a', who: 'zoe', text: "you're built in 1990. there's a difference.", result: 'bye' },
      { id: 'z5b', who: 'zoe', text: "...ok that was weirdly nice. stop. i don't have the emotional bandwidth, i have nine pad thais on the back.", result: 'bye' },
      { id: 'z5c', who: 'zoe', text: "obviously. but my rating drops if the food goes cold. i'm a 4.97, i'm not throwing that away for a man in lycra.", result: 'bye' },

      { id: 'z5lost', who: 'zoe', text: "so. i won. you looked like a dad chasing a bus. no shade. ok some shade. quite a lot of shade actually.",
        choices: [
          { text: "I let you win.", next: 'z5l1', rel: -2 },
          { text: "You're the best rider in Paris.", next: 'z5l2', rel: 6 },
        ] },
      { id: 'z5l1', who: 'zoe', text: "you let me win like the eiffel tower lets you climb it. slowly and with a lot of wheezing.", result: 'bye' },
      { id: 'z5l2', who: 'zoe', text: "i know. but it's nice to hear it from a historical figure.", result: 'bye' },

      { id: 'z9', who: 'zoe', text: "critical mass was kind of a vibe ngl. ten thousand bikes. i delivered a burger to someone in the middle of it. 5 stars. they cried.",
        choices: [
          { text: "Admit it. You like me.", next: 'z9a', rel: 3 },
          { text: "Did you share the tip?", next: 'z9b', money: 8 },
        ] },
      { id: 'z9a', who: 'zoe', text: "i tolerate you at like a 6 out of 10. which for me is basically a wedding.", result: 'bye' },
      { id: 'z9b', who: 'zoe', text: "here. eight euros. don't tell anyone, i have a reputation for being dead inside.", result: 'tip' },

      { id: 'z10', who: 'zoe', text: (x) => "pax is finished. his scooters are in the seine. the fish are subscribed now. " +
          (rel(x, 'zoe') > 30 ? "you're ok, jm. like, actually. don't make it weird." : "you're… fine. you're a fine man. a fine old man."),
        choices: [
          { text: "Team up? Courier and thief?", next: 'z10a', rel: 5, set: { zoe_partner: true } },
          { text: "Call me boomer one more time.", next: 'z10b' },
        ] },
      { id: 'z10a', who: 'zoe', text: "50/50. and you don't explain the 1998 tour to me ever again. that's the deal.", result: 'partner' },
      { id: 'z10b', who: 'zoe', text: "boomer. ok boomer-on-a-bike. ok legacy rider. ok retro-pedaller. i have more. i have so many more.", result: 'bye' },
    ])
  },
  texts: [
    "ok boomer-on-a-bike",
    "saw you on the quai. your form is very 'museum exhibit'",
    "u up? jk i don't care. there's a cop on rue oberkampf. you're welcome",
    "your bike is beige. like your personality. like the 1990s",
    "pax's scooters are blocking the canal again. i'm keying their apps. emotionally",
    "do you stretch or do you just creak",
    "delivered a pizza to a guy who had a poster of you. he was 60. that's your demographic",
    "fastest route to bastille is not the one you took. it's never the one you took",
    "lol you got busted. classic",
    "ngl you rode well today. deleting this in 5 seconds",
    "if you die on the périphérique can i have your gloves",
    "brb doing 40 in a 30 with a poke bowl",
  ],
  phoneLines: [
    "why are you calling. who calls. are you ok. are you 104",
    "i'm mid-delivery. this is a voicemail. it's me pretending to be a voicemail. beep.",
    "if this is about the race, no. if this is about pad thai, also no.",
    "you're on speaker. the customer says hi. she says you look old in your profile pic.",
    "text me like a normal person. or don't. honestly don't.",
    "zoé's not here. this is her bike. the bike says 'ok boomer'.",
  ],
}

// ------------------------------------------------------------------------------------------------ PAX

const pax: NpcDef = {
  id: 'pax',
  name: 'Pierre-Alexandre "PAX" de Valmont',
  role: 'founder & CEO, Trottinette.ai',
  colour: '#b14cff',
  emoji: '🛴',
  voice: "TED-talk tech bro. Talks in keynote cadence with pauses for applause that never comes. 'Disrupt', " +
    "'synergy', 'mobility-as-a-lifestyle', 'let that sink in'. Sees bicycles as 'legacy hardware'. Genuinely " +
    "believes he is the hero. Never angry, only 'disappointed in your adoption curve'.",
  home: 'paxHQ',
  hub(s) {
    const st = storyStage(s)
    const start = st < 6 ? 'p0' : st >= 10 ? 'p10' : flag(s, 'pax_pitched') ? 'p6b' : 'p6'
    return tree(start, [
      { id: 'p0', who: 'pax', text: "JM. Can I call you JM? I'm going to call you JM. Close your eyes. Imagine a city. ...Now imagine it with no friction. That city? Is a subscription. Let that sink in.",
        choices: [
          { text: "I opened my eyes halfway through.", next: 'p0a', rel: -2 },
          { text: "What's the job?", next: 'p0b', rel: 3 },
          { text: "Is the subscription cheese-flavoured?", next: 'p0c' },
        ] },
      { id: 'p0a', who: 'pax', text: "And THAT, JM, is the courage of a disruptor. I'm putting that on a slide. Unattributed.", result: 'bye' },
      { id: 'p0b', who: 'pax', text: "Love the energy. Love the bias for action. We'll circle back. My people will put fourteen minutes in your calendar. Bring your passion. And no bicycle.", result: 'bye' },
      { id: 'p0c', who: 'pax', text: "Funny. Not scalable. But funny. We're piloting a dairy vertical in Q3. Can't say more. NDA. You've signed it by listening.", result: 'bye' },

      { id: 'p6', who: 'pax', text: "So now you know. The Bicycle Prohibition Act. JM, every revolution looks like a crime to the people being revolutionised. The bicycle? 1817 technology. Two wheels and a sweaty man. We can do better. We can do… a monthly plan.",
        choices: [
          { text: "You're banning bicycles. In PARIS.", next: 'p6a', rel: -3, set: { pax_pitched: true } },
          { text: "What's in it for me?", next: 'p6b0', set: { pax_pitched: true } },
          { text: "Do the scooters have bells?", next: 'p6c', set: { pax_pitched: true } },
        ] },
      { id: 'p6a', who: 'pax', text: "I'm not banning. I'm sunsetting. Big difference. One is cruel. The other has a gradient on the logo.", result: 'bye' },
      { id: 'p6b0', who: 'pax', text: "Equity. Well, 'equity'. Air quotes are load-bearing. A lifetime Trottinette Platinum pass. 12% off Thursdays. And the honour of being on the right side of disruption.",
        choices: [
          { text: "Pass.", next: 'p6pass', rel: -2 },
          { text: "Make it 13% and we'll talk.", next: 'p6neg', rel: 2 },
        ] },
      { id: 'p6pass', who: 'pax', text: "Disappointed in your adoption curve, JM. But I respect it. I don't, actually. I'm just trained to say that.", result: 'bye' },
      { id: 'p6neg', who: 'pax', text: "Thirteen. Bold. I'll take it to the board. The board is me in a different hoodie. ...The board says no.", result: 'bye' },
      { id: 'p6c', who: 'pax', text: "Bells are a legacy UX pattern. Our scooters emit a soft notification sound and a push alert to your phone that says: 'You've been passed. Upgrade?'", result: 'bye' },

      { id: 'p6b', who: 'pax', text: (x) => "JM! Back to iterate? I saw you've stolen " + x.stats.bikesStolen + " bicycles. That's a strong signal. You're already decentralising the bike market. You're one of us. You just don't know it yet.",
        choices: [
          { text: "I'm going to stop you, PAX.", next: 'p6b1', rel: -4, set: { pax_warned: true } },
          { text: "Fourteen minutes is up. Bye.", next: 'p6b2' },
          { text: "Do you ever... go outside?", next: 'p6b3' },
        ] },
      { id: 'p6b1', who: 'pax', text: "Love that. Conflict is just collaboration that hasn't been monetised. See you at the Hôtel de Ville. I'll be the one with the pen. And a ring light.", result: 'bye' },
      { id: 'p6b2', who: 'pax', text: "Respect for the timebox. I've been timeboxing since I was six. My mother scheduled hugs. Quarterly. It made me who I am.", result: 'bye' },
      { id: 'p6b3', who: 'pax', text: "Outside is just a UI we haven't designed yet. I go 'outside' every morning. In VR. It's a beach. No bicycles. Peaceful.", result: 'bye' },

      { id: 'p10', who: 'pax', text: "JM. Okay. So. Huge learnings. The act failed, the scooters are in the Seine, the board — me — has fired me. I'm pivoting. To a podcast. About failure. It's called 'Fail Forward (On A Scooter)'. Would you come on as a guest?",
        choices: [
          { text: "Absolutely not.", next: 'p10a', rel: -1 },
          { text: "Only if you ride a bike to the studio.", next: 'p10b', rel: 4, set: { pax_bike: true } },
        ] },
      { id: 'p10a', who: 'pax', text: "Noted. That's a 'not yet'. Everything is a not yet. Even death. I've invested in that too.", result: 'bye' },
      { id: 'p10b', who: 'pax', text: "A bicycle. Me. Analogue. Pedals. ...You know what? Disruptive. Nobody in tech is doing bicycles. I'll call it… Vélo.ai. Oh no. I'm doing it again.", result: 'bye' },
    ])
  },
  texts: [
    "📅 Invite: 'Synergy Sync (JM x PAX)' — 14 min — Optional: your soul",
    "JM, thrilled to share that I've disrupted breakfast. It's a scooter now.",
    "Quick one: are you open to being disrupted? Asking for a pitch deck.",
    "📅 Invite: 'Bike-Free Paris: A Vision' — Hôtel de Ville — Dress code: hoodie under blazer",
    "I'm humbled and honoured to announce I've been named Paris's #1 Visionary by a list I made.",
    "Let's hop on a quick call to align on why you're wrong.",
    "Agree? 👇 The bicycle is a horse that forgot how to have a subscription.",
    "📅 Reminder: 'Fireside Chat' in 5 min. There is no fire. Fires aren't scalable.",
    "Hustle tip: I sleep 2 hours. The other 22 I'm 'ideating'. My doctor is concerned. My doctor is not a visionary.",
    "Mobility-as-a-lifestyle. Lifestyle-as-a-service. Service-as-a-mobility. It's a circle. That's the point.",
    "Your 7-day free trial of Not Being Disrupted has expired.",
    "📅 Invite declined by: Gérard ('who is this'). Rescheduling.",
    "Great to connect! I've endorsed you for 'Stealing' and 'Legacy Hardware'.",
  ],
  phoneLines: [
    "JM! Love that you're calling. I'm going to put you on hold while I put the hold on hold. Disruption.",
    "Can't talk, I'm keynoting. To a mirror. The mirror is very engaged.",
    "Quick sync? I have nine seconds. Eight. That's the culture.",
    "If you're calling to join the movement, press 1. If you're calling to be wrong, you're already doing it.",
    "This is PAX's AI assistant, PAX-AI. PAX is busy being PAX. I'm also PAX. Hi.",
    "We don't do phone calls anymore, JM. We do 'voice-first relationship moments'. This one's over.",
  ],
}

// ------------------------------------------------------------------------------------------------ Le Mime

const mime: NpcDef = {
  id: 'mime',
  name: 'Le Mime',
  role: 'silent informant',
  colour: '#f5f5f5',
  emoji: '🎭',
  voice: "Never speaks. Every line is a stage direction in *italics* (*asterisks*): an invisible box, a rope, a wall, " +
    "a very small sad trumpet. He is the best-informed man in Paris and communicates it entirely through pantomime. " +
    "He has exactly one word, saved for the finale; it is never used in a hub.",
  home: 'mimeCorner',
  hub(s) {
    const st = storyStage(s)
    const start = st < 7 ? 'm0' : st >= 10 ? 'm10' : st >= 8 ? 'm8' : 'm7'
    return tree(start, [
      { id: 'm0', who: 'mime', text: "*is trapped in an invisible box. Notices JM. Points at a sign on the box. The sign is also invisible. It says, apparently, 'INFORMATION'.*",
        choices: [
          { text: "Do you know anything about PAX?", next: 'm0a', rel: 2 },
          { text: "(Mime being trapped in a box back at him.)", next: 'm0b', rel: 6, set: { mime_mimed_back: true } },
          { text: "Just say it, mate.", next: 'm0c', rel: -3 },
        ] },
      { id: 'm0a', who: 'mime', text: "*mimes a man on a scooter. Mimes the scooter running over a bicycle. Mimes crying. Mimes a calendar invite. Shudders.*", result: 'bye' },
      { id: 'm0b', who: 'mime', text: "*is stunned. Taps JM's invisible box. Opens a tiny invisible door in it. Steps inside. Now they are both in JM's box. It is cramped. He seems happy.*", result: 'bye' },
      { id: 'm0c', who: 'mime', text: "*clutches heart. Staggers. Mimes writing a strongly worded letter. Mimes posting it. Mimes the letter coming back, marked 'RETURN TO SENDER: TOO LOUD'.*", result: 'bye' },

      { id: 'm7', who: 'mime', text: (x) => "*pulls three invisible documents from an invisible briefcase. Mimes PAX handing an envelope to a fat councillor. Mimes the councillor getting fatter.*" +
          (x.stars > 0 ? " *Then notices JM's wanted stars. Mimes a Segway. Mimes ducking.*" : ""),
        choices: [
          { text: "Thanks for the tip.", next: 'm7a', rel: 3 },
          { text: "Here, a tip for you. (€5)", next: 'm7b', money: -5, rel: 8, set: { mime_tipped: true } },
          { text: "Can you mime where the next document is?", next: 'm7c' },
        ] },
      { id: 'm7a', who: 'mime', text: "*bows deeply. So deeply he gets stuck. Mimes calling for help. Silently. Nobody comes. He accepts it with grace.*", result: 'bye' },
      { id: 'm7b', who: 'mime', text: "*holds the coin up to the light. Mimes it being the most beautiful coin in Paris. Pockets it in an invisible pocket. It falls through. Picks it up. Pockets it in a real pocket. Winks.*", result: 'tip' },
      { id: 'm7c', who: 'mime', text: "*mimes a tall tower. A large church. A man eating a crêpe very aggressively. Then shrugs, which means: 'figure it out, you are the protagonist'.*", result: 'bye' },

      { id: 'm8', who: 'mime', text: "*mimes riding a bicycle. A golden one. Mimes four policemen on Segways chasing it. Mimes JM getting away. Mimes applause. Mimes being moved by his own applause.*",
        choices: [
          { text: "You saw the heist?", next: 'm8a' },
          { text: "(Silently applaud him.)", next: 'm8b', rel: 6 },
        ] },
      { id: 'm8a', who: 'mime', text: "*mimes being up a lamppost with binoculars. Mimes eating popcorn. Mimes the popcorn being excellent.*", result: 'bye' },
      { id: 'm8b', who: 'mime', text: "*places a hand on his heart. A single invisible tear. He catches it in an invisible jar and gives it to JM. Do not lose it.*", set: { mime_tear: true }, result: 'bye' },

      { id: 'm10', who: 'mime', text: (x) => "*opens his mouth. JM leans in. The whole Place du Tertre goes quiet.* *...He closes it again. Mimes 'once was enough'.*" +
          (flag(x, 'mime_tear') ? " *Points at JM's pocket, where the invisible jar is. Nods approvingly.*" : ""),
        choices: [
          { text: "Say it again!", next: 'm10a', rel: -1 },
          { text: "Merci, mon ami.", next: 'm10b', rel: 5 },
        ] },
      { id: 'm10a', who: 'mime', text: "*mimes a very long contract. Points at a clause. The clause says: ONE WORD. Mimes a union lawyer.*", result: 'bye' },
      { id: 'm10b', who: 'mime', text: "*hugs JM. Mimes the hug lasting forever. It lasts four seconds. He leaves through an invisible door. It's a revolving door. He comes back. Leaves again.*", result: 'bye' },
    ])
  },
  texts: [
    "🎭",
    "🤐📦",
    "🛴➡️🏛️💰😠",
    "👀🚔🚔🚔",
    "🥐❓",
    "🧱🖐️🖐️🧱",
    "📄📄📄🔍",
    "🚲❤️",
    "🙊🙉🙈🫡",
    "🌧️☂️(🫥)",
    "🐟🛴🌊😂",
    "🕰️🏃‍♂️💨",
  ],
  phoneLines: [
    "*the line is silent. Very expressively silent. You can hear him miming a telephone.*",
    "*he answers. Breathes once, meaningfully. Hangs up an invisible phone. The real one stays on.*",
    "*you hear the sound of a man pulling an invisible rope, very hard, for a long time.*",
    "*silence. Then, faintly, the sound of white gloves waving.*",
    "*he taps out something in Morse on the receiver. It is not Morse. It is a rhythm. It is quite catchy.*",
  ],
}

// ------------------------------------------------------------------------------------------------ Mamie Josette

const josette: NpcDef = {
  id: 'josette',
  name: 'Mamie Josette',
  role: 'legendary bike thief, 82',
  colour: '#e87fb3',
  emoji: '🍪',
  voice: "The sweetest grandmother voice in Paris and the most terrifying competence. Offers biscuits and " +
    "lock-picking lessons in the same sentence. Calls JM 'mon poussin'. Remembers every bike she stole since 1961 " +
    "by name and still has most of them. Never threatens, only worries — which is worse.",
  home: 'josetteFlat',
  hub(s) {
    const st = storyStage(s)
    const start = st < 2 ? 'j0' : st >= 10 ? 'j10' : st >= 8 ? 'j8' : s.stats.timesBusted > 2 ? 'jBust' : 'j2'
    return tree(start, [
      { id: 'j0', who: 'josette', text: "Come in, mon poussin, come in! Have a madeleine. Now, which hand do you hold a tension wrench with? Don't think, just answer. Mamie can tell.",
        choices: [
          { text: "The left?", next: 'j0a', rel: 3 },
          { text: "Mamie, I'm not here to steal bikes.", next: 'j0b' },
          { text: "Can I just have the madeleine?", next: 'j0c', rel: 1 },
        ] },
      { id: 'j0a', who: 'josette', text: "Good boy. Your grandfather was a lefty too. He could open a Neiman lock with a hairpin and a compliment. I married him for both.", result: 'bye' },
      { id: 'j0b', who: 'josette', text: "Of course not, poussin. Nobody is, at first. Have another madeleine. They're lemon. Lemon juice also loosens rusty shackles, but that's just a fun fact.", result: 'bye' },
      { id: 'j0c', who: 'josette', text: "Take two. One for now, and one to wedge in a cable lock while the policeman looks at the pigeons. Mamie's joking. Mamie is not joking.", result: 'bye' },

      { id: 'j2', who: 'josette', text: (x) => "Mon poussin! " + (x.stats.bikesStolen > 0
          ? x.stats.bikesStolen + " bicycles already! At your age I had done two hundred, but there were fewer cameras and more bicycles. Biscuit?"
          : "Still no bicycles borrowed? Mamie is a little worried. Biscuit?"),
        choices: [
          { text: "Teach me something new, Mamie.", next: 'j2teach', rel: 3 },
          { text: "Just the biscuit, please.", next: 'j2bis', rel: 1 },
          { text: "Is there tea? Something not illegal?", next: 'j2tea' },
        ] },
      { id: 'j2teach', who: 'josette', text: "Always look behind you before you steal a bike, poussin. Not for police. For other old ladies. We're everywhere, and we're faster than we look.", result: 'bye' },
      { id: 'j2bis', who: 'josette', text: "There. Sablé. My own recipe: butter, sugar, and a little file baked inside, in case you're ever arrested. I'm joking, there's no file. Check anyway.", result: 'bye' },
      { id: 'j2tea', who: 'josette', text: "There's tea, poussin. The teapot I stole from the Élysée in 1974. Giscard never noticed. Milk?", result: 'bye' },

      { id: 'jBust', who: 'josette', text: (x) => "Busted " + x.stats.timesBusted + " times, poussin? Oh dear. Oh dear, oh dear. Mamie is not angry. Mamie is just knitting faster.",
        choices: [
          { text: "The Segways are fast, Mamie.", next: 'jBust1' },
          { text: "Sorry, Mamie. I'll do better.", next: 'jBust2', rel: 4, money: 10, set: { josette_pocket_money: true } },
        ] },
      { id: 'jBust1', who: 'josette', text: "Segways go twelve kilometres an hour, poussin. I was outrunning the gendarmerie in 1965 on a bicycle with a goat in the basket. The goat helped. You must find your goat.", result: 'bye' },
      { id: 'jBust2', who: 'josette', text: "I know you will. Here, ten euros, for the fines. Don't tell your uncle. He'd borrow it. He'd borrow the knitting.", result: 'bye' },

      { id: 'j8', who: 'josette', text: (x) => "The Golden Vélib'! Mon poussin, I tried for that one in 1971. Brigitte's fiancé was guarding it. We were all so young." +
          (/gold/i.test(x.bike) ? " And you're riding it? In front of my window? Darling. Hide it under a tea towel at least." : ""),
        choices: [
          { text: "I couldn't have done it without you.", next: 'j8a', rel: 6 },
          { text: "Was it hard, back then?", next: 'j8b' },
        ] },
      { id: 'j8a', who: 'josette', text: "No, you couldn't. But you were very brave about it. Have a chouquette. They're from the boulangerie on Belleville. I paid for them, for once. Felt strange.", result: 'bye' },
      { id: 'j8b', who: 'josette', text: "Everything was hard back then, poussin. The locks were iron, the policemen were iron, the bread was iron. But nobody had an app to find their bike. Golden age.", result: 'bye' },

      { id: 'j10', who: 'josette', text: "You saved the bicycles, poussin. Now, I've made a tarte tatin and I've changed my will. You get the tarte. The fourteen hundred bicycles in the cellar go to the nation.",
        choices: [
          { text: "Fourteen HUNDRED?", next: 'j10a' },
          { text: "Can I have the tarte now?", next: 'j10b', rel: 3 },
        ] },
      { id: 'j10a', who: 'josette', text: "Give or take. I stopped counting at the Pompidou years. There's a tandem in there that belonged to a minister. Don't tell him. He's dead. Don't tell him anyway.", result: 'bye' },
      { id: 'j10b', who: 'josette', text: "Of course, poussin. Mind the knife. Not because it's sharp — because it's evidence. Eat up.", result: 'bye' },
    ])
  },
  texts: [
    "Coucou poussin! I made madeleines. Also there's a carbon Pinarello outside Monoprix on Rue de Belleville, cable lock only. Kisses",
    "Did you eat? You look thin on the camera at the Bastille. Mamie has access. Don't ask",
    "Tip of the day: a man in a hurry never checks his bike. A man with a croissant checks it twice. Avoid croissant men",
    "Your grandfather would be so proud. Of the stealing. Not of the lycra",
    "Knitting you a scarf. Also a lock-pick case. In the same wool. Matching",
    "Poussin, the police are on Avenue Parmentier. I'm on my balcony. I see everything. Love Mamie",
    "Remember: sweet smile, firm wrist, never run until you've rounded the corner",
    "My friend Odette's grandson has a nice bike. Leave that one. Odette knows people. I know Odette",
    "I've been to the doctor. He says I have the heart of a 60-year-old. I asked where he'd put it. Ha ha! Joke for you",
    "Come to tea Sunday. Bring a bike. Not yours",
    "😘🍪🔓",
    "Mamie found your old Tour de France poster. I've put it in the downstairs toilet. Pride of place",
  ],
  phoneLines: [
    "Allô? Poussin! Just checking you're warm. And not followed. Are you followed? Turn left twice. Now right. Good.",
    "Mamie's at the market, darling. The fishmonger's bicycle is unlocked. I'm not saying anything. I'm just saying it.",
    "Come for soup? It's leek. Leek is good for the knees and for jamming a padlock, but only cold.",
    "I'm watching my programme, poussin. The one with the policemen. They're so slow. Bless them.",
    "No news, my love. Just calling to say Mamie loves you, and wipe your fingerprints off the bell.",
    "Oh, poussin, I was just thinking about you. And about a Peugeot I stole in 1963. You remind me of it. Shiny. A bit squeaky.",
  ],
}

// ------------------------------------------------------------------------------------------------ Kevin from Ohio

const kevin: NpcDef = {
  id: 'kevin',
  name: 'Kevin from Ohio',
  role: 'lost American tourist',
  colour: '#e03131',
  emoji: '🧢',
  voice: "LOUD. Thrilled by everything. Mispronounces every French word with total confidence ('Champs-Uh-Lees', " +
    "'Noter Dame', 'Mont-Martree', 'kwah-SANT', 'Lover Museum'). Permanently lost, permanently grateful. Gives " +
    "awful tips and dollar bills. Thinks JM is a 'local influencer'. Pure heart, zero geography.",
  home: 'kevinSpot',
  hub(s) {
    const st = storyStage(s)
    const start = st < 3 ? 'k0' : st >= 10 ? 'k10' : st >= 9 ? 'k9' : flag(s, 'kevin_helped') ? 'kAgain' : 'k3'
    return tree(start, [
      { id: 'k0', who: 'kevin', text: "HEY! BONJOOR! Excuse me, buddy! Do you speak English? I'm trying to find the Eye-full Tower. I've been walking for six hours and I keep ending up at this big pointy metal thing.",
        choices: [
          { text: "That IS the Eiffel Tower. Behind you.", next: 'k0a', rel: 3, money: 1 },
          { text: "Keep walking. North. For days.", next: 'k0b', rel: -2 },
          { text: "Welcome to Paris, Kevin.", next: 'k0c', rel: 2 },
        ] },
      { id: 'k0a', who: 'kevin', text: "NO WAY. That's IT? It's so... TALL! It's like the one in Vegas but French-er! Buddy, you're a lifesaver. Here — a dollar! Tip! That's how we do it in Ohio!", result: 'bye' },
      { id: 'k0b', who: 'kevin', text: "North! Got it! You guys are so helpful! Everyone said Parisians were rude, but you just gave me a WHOLE direction!", result: 'bye' },
      { id: 'k0c', who: 'kevin', text: "How'd you know my name?! Oh — my hat. My wife made it. It also says my blood type and my hotel. The Hotel Dee Ville. Is that near here?", result: 'bye' },

      { id: 'k3', who: 'kevin', text: "BUDDY! It's ME! Kevin! Quick question: is the Lover Museum the one with the Mona Lisa or the one with the little guy who's thinking? I need to know before I buy the wrong snow globe.",
        choices: [
          { text: "The Louvre has the Mona Lisa.", next: 'k3a', rel: 3, set: { kevin_helped: true } },
          { text: "The thinking guy IS the Mona Lisa.", next: 'k3b', set: { kevin_helped: true } },
          { text: "Kevin, buy both snow globes.", next: 'k3c', rel: 2, money: 3, set: { kevin_helped: true } },
        ] },
      { id: 'k3a', who: 'kevin', text: "The LOO-ver! Like a bathroom! Got it! Here's a tip for YOU, buddy: never order 'a coke' at a café. Order 'oon Coca'. They LOVE that. They love it so much they charge you nine euros.", result: 'bye' },
      { id: 'k3b', who: 'kevin', text: "Wow. I did NOT know she was thinking. That explains the smile. She's got a plan. Respect, lady.", result: 'bye' },
      { id: 'k3c', who: 'kevin', text: "BOTH?! You're a genius! This is why I love Europe — they let you just DO things! Here, have three bucks. Is that a lot here? Don't tell me.", result: 'bye' },

      { id: 'kAgain', who: 'kevin', text: (x) => "BUDDY! I've been to the Champs-Uh-Lees, the Noter Dame, AND the Arc de Tree-OMF! " +
          (x.stats.bikesStolen > 3 ? "Also every time I see you, you're on a different bike! You must be RICH! Or a bike guy! A bike influencer!" : "And I got lost at every single one! Best trip ever!"),
        choices: [
          { text: "Need directions, Kevin?", next: 'kA1', rel: 2 },
          { text: "Kevin, it's 'Champs-Élysées'.", next: 'kA2', rel: 1 },
          { text: "Got any tips?", next: 'kA3' },
        ] },
      { id: 'kA1', who: 'kevin', text: "Always! I'm trying to find Mont-Martree. Is it a mountain? My Fitbit said I climbed it twice but I think I was in the same stairwell.", result: 'bye' },
      { id: 'kA2', who: 'kevin', text: "Shomp-zay-lee-ZAY. Shom-ZELLY-zay. Chomps! Elise! ...You know what, I'm gonna call it 'the big street'. The French love that.", result: 'bye' },
      { id: 'kA3', who: 'kevin', text: "Pro tip: if you say 'merci' really LOUD, you get a discount. Didn't work yet. But I believe in it. Also: the Seine is not a swimming pool. Learned that one yesterday.", result: 'bye' },

      { id: 'k9', who: 'kevin', text: "CRITICAL MASS, BABY! I rode a bike! Me! Kevin! I did not know Paris had so many bikes! Or that a bike has TWO brakes! I learned that at the bottom of Mont-Martree!",
        choices: [
          { text: "You were great out there, Kevin.", next: 'k9a', rel: 5 },
          { text: "Are you hurt?", next: 'k9b' },
        ] },
      { id: 'k9a', who: 'kevin', text: "I'm gonna tell everyone in Ohio. Well, Dayton. Well, my wife. She's gonna say 'Kevin, you said you were going to the Lover'. And I'll say: Linda. I WAS the Lover. Of FREEDOM.", result: 'bye' },
      { id: 'k9b', who: 'kevin', text: "Nope! A very nice old lady caught me! She also took my bike! And my watch! And she gave me a cookie! What a city!", result: 'bye' },

      { id: 'k10', who: 'kevin', text: "Buddy, I'm going home tomorrow. I came for a week. I've been here four months. I don't know how to get to the airport. I've never known how to get anywhere.",
        choices: [
          { text: "Charles de Gaulle. RER B. I'll take you.", next: 'k10a', rel: 6 },
          { text: "Stay, Kevin. Paris needs you.", next: 'k10b', rel: 4, set: { kevin_stays: true } },
        ] },
      { id: 'k10a', who: 'kevin', text: "Charles DE GALL! The guy from the history! Is he gonna be there?! Buddy, I'll miss you. You're my best French friend. You're my only French friend. You're the only person who answered me.", result: 'bye' },
      { id: 'k10b', who: 'kevin', text: "You know what? I WILL. I'll open a diner. 'Kevin's Kwah-Sants'. Bottomless coffee. The French are gonna HATE it. And then they're gonna LOVE it. That's the American dream, baby.", result: 'bye' },
    ])
  },
  texts: [
    "hey buddy!! is the Eye-full Tower closed on tuesdays or is that just me",
    "where is the Champs-Uh-Lees, I'm on the Champs-Uh-Lees",
    "[blurry photo of a pigeon] is this a famous one",
    "ordered a 'kwah-SANT' and the lady laughed for 2 full minutes. great service!!",
    "is the Seine the big river or the big street. asking because I'm wet",
    "found Noter Dame!! the hunchback wasn't home",
    "[blurry photo of a thumb] the Mona Lisa!! she's smaller than you'd think",
    "do I tip the guy who plays accordion on the metro or does he tip me. he gave me a look",
    "Linda says hi. Linda is my wife. Linda says come home. I'm at Mont-Martree",
    "PRO TIP buddy: the Lover Museum is free if you walk in confidently backwards. testing it now",
    "what's 'excuse me where am I' in French. asking for me",
    "i bought a beret! the guy said it was 'très américain'. thanks guy!!",
    "is Versailles a part of Paris or a different country. I'm on the bus and it's been 3 hours",
    "[blurry photo of you] HEY that's YOU! you're famous here buddy!!",
  ],
  phoneLines: [
    "BUDDY! Hold on, I'm in a crêpe line. Is it 'crayp' or 'crep'? The lady says 'go away'. Is that a crêpe?",
    "Hey! Can't talk, I'm at the Arc de Tree-OMF. Or a different arch. They all look like arches!",
    "BONJOOR! I'm practising my French! ...That's all of it. That was the whole French.",
    "Hey buddy, if you see a big guy in a red Ohio hat, that's me! Wave! I'm lost again!",
    "I'm on a boat! Bateaux Mooch! I don't know where it's going, but neither does the boat!",
    "Buddy! Quick one: how do I say 'no thank you' to a guy selling tiny Eiffel Towers? I've bought forty.",
  ],
}

// ------------------------------------------------------------------------------------------------ Docteur Dopage

const doc: NpcDef = {
  id: 'doc',
  name: 'Docteur Dopage',
  role: 'back-alley pharmacist',
  colour: '#8fd14f',
  emoji: '💊',
  voice: "A conspiratorial whisper from a doorway. Sells 'energy croissants', 'legal-ish' espresso and suspicious " +
    "chamois cream. Every offer is short; every disclaimer is enormous and delivered at speed, like a radio ad. " +
    "Claims a medical degree 'from a university that no longer exists, for reasons'.",
  home: 'docAlley',
  hub(s) {
    const st = storyStage(s)
    const start = st >= 10 ? 'd10' : flag(s, 'doc_bought') ? 'dRegular' : s.stats.timesExhausted > 2 ? 'dTired' : 'd0'
    return tree(start, [
      { id: 'd0', who: 'doc', text: "Psst. Pédale. Over here. In the doorway. No, the other doorway. ...Energy croissant?",
        choices: [
          { text: "What's in it?", next: 'd0what' },
          { text: "Yes. One. (€15)", next: 'd0buy', money: -15, set: { doc_bought: true }, rel: 3 },
          { text: "I'm clean, Doc. Banned for smugness, not drugs.", next: 'd0clean', rel: -1 },
        ] },
      { id: 'd0what', who: 'doc', text: "Butter. Flour. Energy. *Disclaimer:* this croissant is not a medicine, a supplement, a food, or a legally recognised object. Side effects may include speed, speech, speech at speed, seeing the 1989 Tour de France, a sudden fluency in Flemish, mild levitation, moderate levitation, an urge to file taxes, and croissant. Not for use by cyclists, non-cyclists, or anyone with a body. Consult a doctor. I am a doctor. Don't consult me.",
        choices: [
          { text: "...One, please. (€15)", next: 'd0buy', money: -15, set: { doc_bought: true, doc_disclaimer_read: true }, rel: 4 },
          { text: "I'll pass.", next: 'd0pass' },
        ] },
      { id: 'd0buy', who: 'doc', text: "Excellent choice. *By accepting this croissant you waive all rights, including the right to remember where you got it, the right to describe me, and the right to the last bite, which belongs to the house.*", result: 'bought' },
      { id: 'd0pass', who: 'doc', text: "Wise. Probably. *This refusal does not constitute a conversation and you have never met me.*", result: 'bye' },
      { id: 'd0clean', who: 'doc', text: "Smugness! There's a cream for that. *Not a cream. Not for that. Do not apply.*", result: 'bye' },

      { id: 'dTired', who: 'doc', text: (x) => "Pédale. You've collapsed " + x.stats.timesExhausted + " times on the cobbles. I watched. I took notes. I have a proposal: espresso. Legal-ish.",
        choices: [
          { text: "Define 'ish'.", next: 'dTired1' },
          { text: "A double. (€10)", next: 'dTired2', money: -10, rel: 3, set: { doc_bought: true } },
        ] },
      { id: 'dTired1', who: 'doc', text: "'Ish' is a legal term meaning 'nobody has checked'. *This espresso is roasted from beans that are beans in spirit. Contains caffeine, the memory of caffeine, and a small amount of something the customs officer called 'very interesting'. May cause heart palpitations, eye palpitations, palpitations of the soul, and the conviction that you can beat Zoé. You cannot beat Zoé. Nothing can.*", result: 'bye' },
      { id: 'dTired2', who: 'doc', text: "Down in one. Good. *Do not operate bicycles, heavy machinery, light machinery, or opinions for twenty minutes. Or do. I'm not your mother. Your mother called, by the way. I said you were fine.*", result: 'bought' },

      { id: 'dRegular', who: 'doc', text: (x) => "My favourite customer. " + (x.money > 200 ? "And you look… liquid. Financially. New stock: chamois cream." : "You look broke. I respect that. I take payment in gossip."),
        choices: [
          { text: "Chamois cream? (€25)", next: 'dR1', money: -25, rel: 2, if: (x) => x.money >= 25 },
          { text: "Here's some gossip: PAX bribed the council.", next: 'dR2', rel: 4, if: (x) => done(x, 6) },
          { text: "Doc, are you actually a doctor?", next: 'dR3' },
        ] },
      { id: 'dR1', who: 'doc', text: "Apply generously. *Formulated for chamois, not humans. May contain chamois. Do not ask how. Cream may become self-aware in warm weather. If cream speaks, do not answer. If cream answers, sell it back to me at cost.*", result: 'bought' },
      { id: 'dR2', who: 'doc', text: "Old news. Their council car parks at the back of my alley. Second Tuesday. I sell them 'pre-meeting confidence lozenges'. *Lozenges legally a hat.*", result: 'bye' },
      { id: 'dR3', who: 'doc', text: "I have a diploma from the University of Upper Lower Moldavia. It closed in 1997. *For reasons not related to me. Unrelated reasons. Several unrelated reasons, any of which may be related to me, but legally are not.*", result: 'bye' },

      { id: 'd10', who: 'doc', text: "The hero of Paris. In my doorway. I'm launching a commemorative product: the Pédale Pastille. It's a mint.",
        choices: [
          { text: "Just a mint?", next: 'd10a' },
          { text: "I'll take one. (€5)", next: 'd10b', money: -5, rel: 3 },
        ] },
      { id: 'd10a', who: 'doc', text: "Just a mint. *This mint has not been evaluated by any agency, and several agencies have expressly declined. Not a mint in the sense of money, a mint in the sense of plants, or a mint in the sense of 'in mint condition'; condition unknown. Results may vary: from fresh breath to winning the Tour de France retroactively. Results have so far been fresh breath.*", result: 'bye' },
      { id: 'd10b', who: 'doc', text: "Enjoy. *By eating this mint you agree that it was your idea.*", result: 'bought' },
    ])
  },
  texts: [
    "psst. new stock. energy croissants. *not energy. not croissants.*",
    "flash sale: espresso 'legal-ish'. *ish subject to change without notice, or with notice, at random*",
    "Pédale. You looked tired on Rue des Martyrs. I have something. *Something is not a substance.*",
    "Delete this message. *By reading it you have already not read it.*",
    "Pharmacie Dopage: open when the green cross flickers. *Green cross may be a bus stop.*",
    "Chamois cream back in stock. *Batch 7 has been recalled by the chamois.*",
    "Did the croissant work? Don't tell me. *Telling me constitutes a review, and I do not accept reviews.*",
    "Zoé bought nothing. She just stared at me and said 'cringe'. *Cringe is not a valid medical diagnosis. I looked.*",
    "Your uncle tried to pay with a cheque. *Cheque not accepted, not cashed, now framed.*",
    "Limited edition: Tour de France throwback pills. They're Tic Tacs. *They're legally Tic Tacs.*",
    "PAX wants a 'productivity microdose'. I sold him oregano. *Oregano not for productivity. PAX not for oregano.*",
    "Staying hydrated? Good. *Hydration not provided, endorsed, or understood by Pharmacie Dopage.*",
  ],
  phoneLines: [
    "Wrong number. *This is the right number. Hang up anyway.*",
    "Can't talk. *Have never talked. This call is a misunderstanding between two telephones.*",
    "No business today, Pédale. *Business has never occurred at this number, which is a laundromat.*",
    "Whisper. WHISPER. ...I said whisper. *Whispering does not constitute consent to a sale.*",
    "I'm in the alley. No, the other alley. *Location subject to change, alley subject to rumour.*",
    "Feeling good? Excellent. That'll be ten euros. *Joke. Mostly. Invoice to follow, possibly in a dream.*",
  ],
}

// ------------------------------------------------------------------------------------------------ export

export const NPCS: Record<NpcId, NpcDef> = { gerard, brigitte, lenteur, zoe, pax, mime, josette, kevin, doc }

/** the dialogue look (name, colour, emoji) for a story NPC */
export function look(id: NpcId): SpeakerLook {
  const n = NPCS[id]
  return { name: n.name, colour: n.colour, emoji: n.emoji }
}
