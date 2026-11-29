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
 *
 * The romance (JM & Zoé): hubs branch on storyStage and rel.zoe (−100..100), read defensively. Story flags read here
 * (set by the missions; any may be absent):
 *   zoe_race_won       boolean   story5 (false = she won; absent = treated as JM won)
 *   zoe_bench_sincere  boolean   story3 bench: JM was sincere
 *   jm_kept_her_bike   boolean   story2: kept Zoé's bike "as a loan, with interest"
 *   jm_confronted_zoe  boolean   story7 choice: confronted her (Zoé's hub also sets it)
 *   jm_forgave_now     boolean   story9 choice: forgave her at once
 *   jm_made_her_earn_it boolean  story9 choice: made her earn it
 * Flags set here: gerard_shipper, gerard_tender, zoe_hub_*, jm_kept_note, mime_pointed_benali, kevin_married_lie,
 * doc_love_potion.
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
    const start = st === 0 ? 'g0' : st >= 10 ? 'g10' : st >= 9 ? 'g9' : st === 8 ? 'g8' : st >= 6 ? 'g6' : flag(s, 'gerard_lent_money') ? 'gLent' : 'g1'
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
          { text: "Tonton... about Zoé.", next: 'gZoe' },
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
          { text: "Tonton... about Zoé.", next: 'gZoe' },
        ] },
      { id: 'gLent2', who: 'gerard', text: "Repaying! Neveu! Between family? Money is a river. It flows. Currently it flows toward the boulangerie. Come, we follow the river.", result: 'bye' },
      { id: 'gLent3', who: 'gerard', text: "A croissant! With YOUR twenty euros! I'll buy a croissant and name it after you. Jean-Michel the Croissant. Golden. Flaky. A bit smug.", result: 'bye' },
      { id: 'gZoe', who: 'gerard', text: (x) => rel(x, 'zoe') > 20
          ? "Zoé! You said Zoé! Neveu, she's the one. She CUT YOU OFF. That is how your aunt and I met: she cut me off at the Bastille in 1979 and I followed her for eleven years. Bring her to the boulangerie!"
          : "Zoé Benali! I said don't. She'll eat you. ...But neveu, she CUT YOU OFF. Do you know who else cut me off? Your aunt. Rue de la Roquette, 1979. Married in '81. She's the one, I can feel it in my inner tubes.",
        choices: [
          { text: "She's a rival, Tonton. That's all.", next: 'gZoe1', rel: 1 },
          { text: "...You really think so?", next: 'gZoe2', rel: 4, set: { gerard_shipper: true } },
        ] },
      { id: 'gZoe1', who: 'gerard', text: "A rival! Ha! Your aunt was my rival for nine months. Then she was my wife for thirty years. Then my rival again, at Scrabble. Rivals is step one, neveu. I have a chart.", result: 'bye' },
      { id: 'gZoe2', who: 'gerard', text: "Do I THINK so? I have already named the children. Don't tell her. Tell her a bit. Tell her the croissants here are very good, which is a lie, and that your uncle is a lovely man, which is true.", result: 'bye' },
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

      { id: 'g8', who: 'gerard', text: "Neveu. Sit. No, sit, sit. I don't want anything. I made a coffee. It's for you. That's all. Your aunt left once, you know, for three days, in 1984. She came back with a melon and an apology. Some people need to ride away to find the way back.",
        choices: [
          { text: "C'est la vie, Tonton.", next: 'g8a' },
          { text: "She took the Vélib' to PAX.", next: 'g8b', rel: 3 },
          { text: "Thank you. For not asking.", next: 'g8c', rel: 8, set: { gerard_tender: true } },
        ] },
      { id: 'g8a', who: 'gerard', text: "C'est la vie, c'est la vie. You said that when they banned you, too. And then you didn't eat for a week. Drink the coffee, my little derailleur. Then we see.", result: 'bye' },
      { id: 'g8b', who: 'gerard', text: "Then she had a reason, neveu. Nobody cuts off Jean-Michel Pédale on a corner for no reason. Find the reason. I'll keep the coffee warm. I'll keep it warm all week.", result: 'bye' },
      { id: 'g8c', who: 'gerard', text: "For once in my life, neveu, I want nothing. Not even the twenty euros. ...Don't get used to it. But tonight, nothing. Just you and the bad coffee.", result: 'bye' },

      { id: 'g9', who: 'gerard', text: (x) => "Critical Mass, neveu! Ten thousand bicycles past my shop! I sold eleven bells and a pump! It is my best day since the Mitterrand years!" +
          (rel(x, 'zoe') > 0 ? " And YOU and HER, at the front, side by side! I cried. I told the whole street: that's my nephew and his rival. His RIVAL. Wink." : ""),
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
          { text: "Zoé's coming too.", next: 'g10c', rel: 6, if: (x) => rel(x, 'zoe') > 0 },
        ] },
      { id: 'g10a', who: 'gerard', text: "For once! Ha! Now, this victory... it calls for twenty euros. I'll pay you back. A Thursday.", result: 'bye' },
      { id: 'g10c', who: 'gerard', text: "ZOÉ is coming? To MY boulangerie? I'll wear the good apron! The one without the hole! Neveu, I said it the first day: she cut you off. That's love. I have been right ONE time in my life and it is THIS time.", result: 'boulangerie' },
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
    "saw you with the courier girl. ZOÉ. she cut you off AGAIN. neveu that's twice. that's a sign. that's two signs",
    "bring Zoé to the boulangerie. I will pretend I didn't invite her. I'm very subtle",
    "your aunt would have LOVED her. she'd have hated you a bit for being slow. like I do. lovingly",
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
    const zr = rel(s, 'zoe')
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
          { text: "Madame... about Mademoiselle Benali.", next: 'b3zoe' },
        ] },
      { id: 'b3zoe', who: 'brigitte', text: () => zr > 30
          ? "Ah. You have the look of a man who has left his Camembert in the sun and is surprised it has opened. Love, Monsieur Pédale, like Roquefort, needs a cave and patience. You have neither. Acquire them."
          : "La Fourche. A Crottin de Chavignol: small, hard, aged far too quickly by circumstance. One does not bite such a cheese, Monsieur Pédale. One waits until it decides you are worth softening for.",
        choices: [
          { text: "And if she never softens?", next: 'b3zoe1', rel: 2 },
          { text: "I'm not in love, Madame.", next: 'b3zoe2' },
        ] },
      { id: 'b3zoe1', who: 'brigitte', text: "Then you will have stood beside a very fine cheese for a very long time. There are worse lives. I have had several of them.", result: 'bye' },
      { id: 'b3zoe2', who: 'brigitte', text: "Of course not. And the Munster in my window is not a smell, it is a 'presence'. Run along, Monsieur Pédale. You are ripening in front of me. It is indecent.", result: 'bye' },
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

      { id: 'b8', who: 'brigitte', text: (x) => done(x, 9)
          ? "So. The girl came back, and the Golden Vélib' did not. I have decided to be philosophical. A cheese one cannot have is the only one that never disappoints."
          : "The Golden Vélib'. Fifty years I wanted it. It was in my hands for nine minutes, then in hers, then in that boy's garage with the ring light. A girl does not ride off with the gold to PAX for the pleasure of his company, Monsieur Pédale. Something in her is owed, or owing. I smell it, but I cannot name the cheese.",
        choices: [
          { text: "Owing what? To whom?", next: 'b8a', rel: 2, if: (x) => !done(x, 9) },
          { text: "I'm sorry, Madame. The job failed.", next: 'b8b', rel: 3 },
          { text: "Was she worth it? Partnering us?", next: 'b8c', rel: 2 },
        ] },
      { id: 'b8a', who: 'brigitte', text: "A Brie that hides its rind is hiding a crack. I do not ask a cheese its secrets; I wait for it to tell me. Go to Belleville, Monsieur Pédale. And do not arrive like a Gorgonzola, all blue and dripping. Arrive like a Comté: firm, and patient, and there.", result: 'bye' },
      { id: 'b8b', who: 'brigitte', text: "The job did not fail. The job changed shelf. I shall put it on PAX's account, and PAX's account, Monsieur Pédale, is about to be... grated.", result: 'bye' },
      { id: 'b8c', who: 'brigitte', text: () => zr > 20
          ? "I hired two to see who was worth keeping. I kept both. I rarely err on a pairing. Époisses and a Chablis; you and La Fourche. Both a little aggressive. Both better together."
          : "Ask me again when you have both stopped sulking. Sulking curdles the milk, and I can smell the milk from here.", result: 'bye' },

      { id: 'b10', who: 'brigitte', text: () => "Bicycles saved. Scooters humiliated. The Vélib' market is… back in season. You did well, Monsieur Pédale. You aged like Comté after all." +
          (zr > 30 ? " And you found your cave. Bring Mademoiselle Benali to the shop. I have a Brillat-Savarin for two. It is the only cheese I sell in pairs." : ""),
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
    "Mademoiselle Benali asked if you had phoned. I told her you are a Beaufort: slow to speak, worth the wait. Do not prove me wrong.",
    "A word on love, Monsieur Pédale: never refrigerate it. It goes chalky and tastes of regret.",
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
          { text: "Why did you really arrest Zoé?", next: 'l4zoe' },
        ] },
      { id: 'l4zoe', who: 'lenteur', text: "Mademoiselle Benali. Her file is THIS thick. *holds hands apart like a man describing a fish.* Red lights, pavements, a fountain. 'She rides like the wind, and she rides like a sin / and she never once rang, not a ding, not a din.' It's my best work. It's eleven volumes.",
        choices: [
          { text: "Can I read it?", next: 'l4zoe1', rel: 2 },
          { text: "You've got a crush on her file.", next: 'l4zoe2', rel: -2 },
        ] },
      { id: 'l4zoe1', who: 'lenteur', text: "Volume four only. It is mostly sketches of her bell. She has no bell. They are sketches of where a bell would be. It is very moving.", result: 'bye' },
      { id: 'l4zoe2', who: 'lenteur', text: "I have a crush on ORDER, Pédale. And she is the opposite of order. That is why the file is so thick. Some men write diaries. I write citations.", result: 'bye' },
      { id: 'l4fav', who: 'lenteur', text: "Always. Cars park in the bike lanes and I am too dignified to approach them. You ring. I watch. The State is grateful. The State is me.", result: 'bye' },
      { id: 'l4poem', who: 'lenteur', text: "'Oh lane of the bicycle, painted so green / why is a van always parked in between? / I fine not the van, for the van is too large / I fine the small cyclist. I'm in charge.' ...I weep every time.", result: 'bye' },
      { id: 'l4cor', who: 'lenteur', text: "Corrupt is a strong word. I prefer 'flexible in rhyme and in law'. Like the great poets. Who were also, often, fined.", result: 'bye' },

      { id: 'l6', who: 'lenteur', text: "Pédale. Trottinette.ai has given the Brigade forty Segways and a karaoke machine. I have doubts. Not many. But they rhyme: 'a gift from a scooter is not truly free / and the scooters are parked on the pavement. On ME.'",
        choices: [
          { text: "Help us stop the Prohibition Act.", next: 'l6a', rel: 3, set: { lenteur_doubts: true } },
          { text: "Enjoy the karaoke, Inspecteur.", next: 'l6b', rel: -1 },
          { text: "Zoé finally bought a bell. Matches mine.", next: 'l6bells', if: (x) => x.items.includes('bell') && rel(x, 'zoe') > 20 },
        ] },
      { id: 'l6bells', who: 'lenteur', text: "Matching bells. You and her. Ding, and then, a little later, ding. Do you know how long I have waited for someone to ding back, Pédale? 'Two bells on two bikes on the Pont des Arts / and one lonely bell in the Brigade's heart.' ...Leave me. I am filing a complaint against myself for envy.", result: 'bye' },
      { id: 'l6a', who: 'lenteur', text: "Officially: no. Unofficially: if there were no more bicycles, whom would I fine? I would have to fine… scooters. They have no bells either. It would be anarchy squared.", result: 'bye' },
      { id: 'l6b', who: 'lenteur', text: "I sang 'Ne me quitte pas' to a Segway. It left anyway. On its own. Sixty metres. Then fell over. Like my career.", result: 'bye' },

      { id: 'l10', who: 'lenteur', text: (x) => "The act is dead. The bicycle lives. And I, Hugo Lenteur, have been promoted, for 'leadership during the crisis'. I was hiding in a bin. A leaderly bin." +
          (rel(x, 'zoe') > 20 ? " Also, I have closed Mademoiselle Benali's file. I have opened a new one. It is called 'Pédale & Benali'. It is already this thick." : ""),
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
  name: 'Zoé "La Fourche" Benali',
  role: 'courier, fastest rider in Paris',
  colour: '#2fb39a',
  emoji: '🚴‍♀️',
  voice: "deadpan. all lowercase, no exclamation marks, ever. roasts jm's age ('ok boomer-on-a-bike'), his lycra and " +
    "his 'tour de france lore'. trusts no one, fixes everything alone, keeps a playlist called 'do not open'. " +
    "sincere only when it costs her something, and then very briefly, and then she changes the subject to food.",
  home: 'zoeSpot',
  hub(s) {
    const st = storyStage(s)
    const r = rel(s, 'zoe')
    const start = st < 2 ? 'z0' : st === 2 ? 'z2' : st === 3 ? 'z3' : st === 4 ? 'z4' : st === 5 ? (s.flags.zoe_race_won === false ? 'z5lost' : 'z5')
      : st <= 7 ? 'z6' : st === 8 ? 'z8' : st === 9 ? 'z9' : 'z10'
    return tree(start, [
      // --- ACT I: rivals
      { id: 'z0', who: 'zoe', text: (x) => done(x, 1)
          ? "oh no. it's the guy i cut off on the corner. you brake like you're apologising to the road. iconic. in a bad way."
          : "oh no. it's the guy from the tour de france. the one who got banned for being smug on a hill. iconic. in a bad way.",
        choices: [
          { text: "It was a descent, actually.", next: 'z0a', rel: 1 },
          { text: "And you are?", next: 'z0b' },
          { text: "Want an autograph?", next: 'z0c', rel: -2 },
        ] },
      { id: 'z0a', who: 'zoe', text: "wow. the precision. the lore. you should do a podcast. nobody would listen but you'd love it.", result: 'bye' },
      { id: 'z0b', who: 'zoe', text: "zoé. people call me la fourche. because i stick it in you on the corners. that's a cycling thing, not a threat. ok it's a bit of a threat.", result: 'bye' },
      { id: 'z0c', who: 'zoe', text: "sure. sign it 'from a man whose knees are older than tiktok'.", result: 'bye' },

      { id: 'z2', who: 'zoe', text: (x) => flag(x, 'jm_kept_her_bike')
          ? "so. you're still on my bike. the loan has interest. the interest is i get to be rude to you forever. we're at day " + (2 + x.stats.bikesStolen % 9) + ". compounding."
          : "you stole my bike. then you gave it back. then you looked at me like a sad golden retriever. pick a genre.",
        choices: [
          { text: "Your bike rides beautifully. Like it's been loved.", next: 'z2a', rel: 4 },
          { text: "Your seat was set for a hobbit.", next: 'z2b', rel: -1 },
          { text: "Josette says she knew your mother.", next: 'z2c', rel: 2 },
        ] },
      { id: 'z2a', who: 'zoe', text: "my mum built that wheel. don't make it a moment. it's a wheel.", result: 'bye' },
      { id: 'z2b', who: 'zoe', text: "it's set for a person who doesn't sit like a deckchair. look it up.", result: 'bye' },
      { id: 'z2c', who: 'zoe', text: "everybody in belleville knew my mother. she fixed half of them. the bikes, i mean. also some of the people. anyway. bye.", result: 'bye' },

      // --- reluctant partners
      { id: 'z3', who: 'zoe', text: (x) => flag(x, 'zoe_bench_sincere')
          ? "partners. brigitte says. i don't do partners. i did talk to you on a bench for like twenty minutes though. nobody saw that. right."
          : "partners. brigitte says. i don't do partners. i do pad thai, and corners, and being alone in a calm and healthy way.",
        choices: [
          { text: "Fifty-fifty. I do the charm, you do the speed.", next: 'z3a', rel: 3 },
          { text: "You can ride in my slipstream if you get tired.", next: 'z3b', rel: -2 },
          { text: "C'est la vie.", next: 'z3c' },
          { text: "I liked the bench.", next: 'z3d', rel: 6, if: (x) => flag(x, 'zoe_bench_sincere') },
        ] },
      { id: 'z3a', who: 'zoe', text: "you do the charm. lol. ok. 70/30 and you carry the époisses. it smells like your shoes.", result: 'bye' },
      { id: 'z3b', who: 'zoe', text: "your slipstream is a museum. i'd have to buy a ticket.", result: 'bye' },
      { id: 'z3c', who: 'zoe', text: "you say that like a shrug with a passport. what does it even mean. don't answer. it means 'i'm scared of feelings, but in french'.", result: 'bye' },
      { id: 'z3d', who: 'zoe', text: "...yeah. the bench was ok. the bench was a good bench. i'm not discussing the bench further. it's a private bench.", set: { zoe_hub_bench_twice: true }, result: 'bye' },

      { id: 'z4', who: 'zoe', text: "for the record i wasn't waiting for you outside the commissariat. i was standing there for an hour because the light was nice. it's a lifestyle.",
        choices: [
          { text: "You were worried.", next: 'z4a', rel: 3 },
          { text: "Lenteur says your file is 'this thick'.", next: 'z4b', rel: 1 },
          { text: "I'd ring a thousand bells for you.", next: 'z4c', rel: 5 },
        ] },
      { id: 'z4a', who: 'zoe', text: "i was worried you'd be bad at it and i'd have to break out myself. which i was about to. with a spoon. ...thanks. for the bells. whatever.", result: 'bye' },
      { id: 'z4b', who: 'zoe', text: "it's thick because he writes in rhyme. 'she rode through a red / and i wish i was dead'. that's a whole page. it's about him.", result: 'bye' },
      { id: 'z4c', who: 'zoe', text: "that's the most boomer thing anyone has ever said to me. ...say it again. no. don't. i heard it.", result: 'bye' },

      // --- something more
      { id: 'z5', who: 'zoe', text: (x) => (r > 30
          ? "you beat me. i'm processing it. also the quay thing. the night ride. i'm processing that slower. "
          : "you beat me. i'm processing it. like a deep fryer. ") +
          (x.stats.metres > 50000 ? "you've ridden like " + Math.round(x.stats.metres / 1000) + " km. touch grass. on a bike." : "anyway. respect, i guess. ew."),
        choices: [
          { text: "I'm just built different.", next: 'z5a', rel: -1 },
          { text: "You were fast. Really.", next: 'z5b', rel: 5 },
          { text: "Ride the quays with me again tonight?", next: 'z5c', rel: 4, set: { zoe_hub_quays_again: true } },
        ] },
      { id: 'z5a', who: 'zoe', text: "you're built in 1990. there's a difference.", result: 'bye' },
      { id: 'z5b', who: 'zoe', text: "...ok that was weirdly nice. stop. i don't have the emotional bandwidth, i have nine pad thais on the back.", result: 'bye' },
      { id: 'z5c', who: 'zoe', text: "maybe. if you don't explain the 1998 tour. and if you ride on my left. it's my good side. i don't have a bad side. it's just my good side.", result: 'bye' },

      { id: 'z5lost', who: 'zoe', text: (x) => "so. i won. you looked like a dad chasing a bus. " +
          (rel(x, 'zoe') > 30 ? "a cute dad. chasing a cute bus. forget i said that. the wind said it." : "no shade. ok some shade. quite a lot of shade actually."),
        choices: [
          { text: "I let you win.", next: 'z5l1', rel: -2 },
          { text: "You're the best rider in Paris.", next: 'z5l2', rel: 6 },
          { text: "The night ride, though.", next: 'z5l3', rel: 4 },
        ] },
      { id: 'z5l1', who: 'zoe', text: "you let me win like the eiffel tower lets you climb it. slowly and with a lot of wheezing.", result: 'bye' },
      { id: 'z5l2', who: 'zoe', text: "i know. but it's nice to hear it from a historical figure.", result: 'bye' },
      { id: 'z5l3', who: 'zoe', text: "the night ride was fine. the river was fine. you were... adjacent to fine. stop smiling with your calves.", result: 'bye' },

      // --- ACT II: warm, evasive (the PAX secret)
      { id: 'z6', who: 'zoe', text: (x) => (rel(x, 'zoe') > 30 ? "hey. you. i saved you a spring roll. it's cold. that's how you know it's love. joke. " : "hey. ") +
          "sorry i missed your call. i was. busy. with a thing. a normal thing. ask me about anything else.",
        choices: [
          { text: "What thing?", next: 'z6what', rel: -2 },
          { text: "Anything else, then. How's the shop?", next: 'z6shop', rel: 2 },
          { text: "You know you can tell me. Whatever it is.", next: 'z6tell', rel: 4 },
          { text: "I saw your name on PAX's payroll.", next: 'z6pax', rel: -4, set: { jm_confronted_zoe: true }, if: (x) => done(x, 7) && !flag(x, 'jm_confronted_zoe') },
        ] },
      { id: 'z6what', who: 'zoe', text: "a thing with a lowercase t. a little t. nothing. ok? there's a cop on oberkampf. i'm going. not because of the question. because of the cop.", result: 'bye' },
      { id: 'z6shop', who: 'zoe', text: "the shop's fine. mum's fine. everything's fine. the scooters are fine. i'm fine. that's five fines. like a lenteur ticket. ...it's not fine. but it's mine. i've got it.", result: 'bye' },
      { id: 'z6tell', who: 'zoe', text: "...i know. that's the problem. go home, jm. ride safe. that's not a roast. i don't have one today. weird day.", result: 'bye' },
      { id: 'z6pax', who: 'zoe', text: "you went through his papers. wow. ok. it's not what it looks like. it's worse and also more boring. i can't. not yet. please don't look at me like a golden retriever.", result: 'bye' },

      // --- the heartbreak: she isn't here
      { id: 'z8', who: 'narrator', text: (x) => "Her spot by the canal is empty. Under a bollard, a delivery receipt, folded once. In biro, lowercase: " +
          "'gone. sorry.' " + (rel(x, 'zoe') > 30 ? "Underneath, crossed out so hard it tore: 'you were the good kind of slow.'" : "Nothing else. Not even a roast."),
        choices: [
          { text: "C'est la vie.", next: 'z8a' },
          { text: "(Keep the note.)", next: 'z8b', set: { jm_kept_note: true } },
        ] },
      { id: 'z8a', who: 'jm', text: "...C'est la vie. (It has never sounded less like armour.)", result: 'bye' },
      { id: 'z8b', who: 'narrator', text: "You fold it into the pocket where the Tour medal used to go. It weighs more.", result: 'bye' },

      // --- ACT III: together
      { id: 'z9', who: 'zoe', text: (x) => flag(x, 'jm_forgave_now')
          ? "you forgave me in like four seconds. that's insane. i had a whole speech. it had slides. ...critical mass was kind of a vibe ngl."
          : flag(x, 'jm_made_her_earn_it')
            ? "still earning it. i fixed your brakes. and your gears. and your saddle, it was set for a deckchair. that's three. how many is it. don't say a number."
            : "critical mass was kind of a vibe ngl. three hundred bikes. and you at the front. looking smug. on purpose this time.",
        choices: [
          { text: "Admit it. You like me.", next: 'z9a', rel: 3 },
          { text: "You came back. That's what counts.", next: 'z9b', rel: 6 },
          { text: "Next time, tell me. Before the gold bike.", next: 'z9c', rel: 2 },
        ] },
      { id: 'z9a', who: 'zoe', text: (x) => rel(x, 'zoe') > 40
          ? "i like you at like a 9 out of 10. which for me is basically a wedding. kevin's going to be unbearable."
          : "i tolerate you at like a 6 out of 10. which for me is basically a wedding.", result: 'bye' },
      { id: 'z9b', who: 'zoe', text: "i didn't come back. i rode in a big circle very fast and you happened to be at the end of it. ...yeah. ok. i came back.", result: 'bye' },
      { id: 'z9c', who: 'zoe', text: "deal. no more secrets. except the playlist. the playlist stays closed. it's called 'do not open' for legal reasons.", result: 'bye' },

      { id: 'z10', who: 'zoe', text: (x) => "pax is finished. his scooters are in the seine. the fish are subscribed now. " +
          (rel(x, 'zoe') > 40 ? "and the shop has a new sign. 'benali & pédale'. i let you have the ampersand. it's the best letter." :
            rel(x, 'zoe') < -10 ? "you're still annoying. i'm still faster. we're still here. apparently that's a relationship." :
              "you're ok, jm. like, actually. don't make it weird."),
        choices: [
          { text: "Ride with me tomorrow?", next: 'z10a', rel: 5, set: { zoe_partner: true } },
          { text: "Call me boomer one more time.", next: 'z10b' },
          { text: "C'est la vie.", next: 'z10c', rel: 3 },
        ] },
      { id: 'z10a', who: 'zoe', text: "tomorrow and the day after. 50/50. and you never explain the 1998 tour to me again. ...ok you can explain it once. on the tandem. i'll pretend to sleep.", result: 'partner' },
      { id: 'z10b', who: 'zoe', text: "boomer. ok boomer-on-a-bike. ok legacy rider. ok my legacy rider. that one slipped out. i have more. i have so many more.", result: 'bye' },
      { id: 'z10c', who: 'zoe', text: "you used to say that like a door closing. now it sounds like a door left open. disgusting. come here.", result: 'bye' },
    ])
  },
  // a romance in miniature (sent at random, but written in order)
  texts: [
    "ok boomer-on-a-bike",
    "saw you on the quai. your form is very 'museum exhibit'",
    "fastest route to bastille is not the one you took. it's never the one you took",
    "do you stretch or do you just creak",
    "there's a cop on rue oberkampf. you're welcome. this is not friendship",
    "lol you got busted. classic. ...you ok though",
    "pax's scooters are blocking the canal again. i'm keying their apps. emotionally",
    "ngl you rode well today. deleting this in 5 seconds",
    "saved you a spring roll. it's cold. eat it anyway",
    "u up. not in a weird way. ok maybe in a weird way",
    "the quays at night are better with you on my left. that's a cycling observation",
    "added a song to the playlist. no you can't see it",
    "missed your call. sorry. i'll explain. not today",
    "if you die on the périphérique i'm keeping your gloves. and also i'd be sad. mostly about the gloves",
    "goodnight jm. ride safe. that's all. that's the whole text",
  ],
  phoneLines: [
    "why are you calling. who calls. are you ok. are you 104",
    "i'm mid-delivery. this is a voicemail. it's me pretending to be a voicemail. beep.",
    "if this is about the race, no. if this is about pad thai, also no. if it's about you... maybe. talk fast.",
    "you're on speaker. the customer says hi. she says you look old in your profile pic. i said he's not old, he's vintage. ...don't.",
    "text me like a normal person. or don't. ok do.",
    "zoé's not here. this is her bike. the bike says 'ok boomer'. the bike also says come by the canal later.",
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
    const start = st < 6 ? 'p0' : st >= 10 ? 'p10' : st >= 8 ? 'p8' : flag(s, 'pax_pitched') ? 'p6b' : 'p6'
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
          { text: "Stay away from Zoé.", next: 'p6z', rel: -3, set: { pax_pitched: true } },
        ] },
      { id: 'p6z', who: 'pax', text: "Zoé? JM, Zoé is a 10x rider. Fastest in Paris, 4.97 rating, zero churn. You're a 0.5x. Respectfully. I'm offering her a platform. You're offering her... knee braces. Let the market decide. The market is me.", result: 'bye' },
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
          { text: "What does Zoé owe you?", next: 'p6bz', rel: -2 },
        ] },
      { id: 'p6bz', who: 'pax', text: "Owe is such a legacy word. Zoé and I have an 'aligned incentive structure'. It's private, JM. Like her playlist. Which I've seen. It's mostly about a man with old knees. Not me. My knees are on a subscription.", result: 'bye' },
      { id: 'p6b1', who: 'pax', text: "Love that. Conflict is just collaboration that hasn't been monetised. See you at the Hôtel de Ville. I'll be the one with the pen. And a ring light.", result: 'bye' },
      { id: 'p6b2', who: 'pax', text: "Respect for the timebox. I've been timeboxing since I was six. My mother scheduled hugs. Quarterly. It made me who I am.", result: 'bye' },
      { id: 'p6b3', who: 'pax', text: "Outside is just a UI we haven't designed yet. I go 'outside' every morning. In VR. It's a beach. No bicycles. Peaceful.", result: 'bye' },

      { id: 'p8', who: 'pax', text: (x) => done(x, 9)
          ? "JM. So she came back to you. Fascinating. A 10x rider choosing a 0.5x. Statistically it's an outlier. Emotionally it's... no, I don't have that module. Hôtel de Ville. Bring your tandem. I'll bring a fleet."
          : "JM! Heads up: Zoé delivered. Like I said: 10x. She brought me the Golden Vélib', I cleared a little line on a spreadsheet. Everyone wins. Except you. You're a learning.",
        choices: [
          { text: "You'll lose her, PAX. You never had her.", next: 'p8a', rel: -3 },
          { text: "C'est la vie.", next: 'p8b' },
        ] },
      { id: 'p8a', who: 'pax', text: "I don't 'have' people, JM. I onboard them. And she's churning. I know. I've got a dashboard for it. The line is pointing at you. I hate that line.", result: 'bye' },
      { id: 'p8b', who: 'pax', text: "'C'est la vie.' Love that. Legacy wisdom. I'm going to put it on a mug and sell it back to you at a 400% margin.", result: 'bye' },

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
    "Real talk, JM: Zoé is a 10x rider. You're a 0.5x. I say that with love. Well, with metrics.",
    "📅 Invite: 'Zoé x PAX: Mentorship Sync' — Declined by: Zoé ('lol no'). Rescheduling. Rescheduling. Rescheduling.",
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
    const start = st < 7 ? 'm0' : st >= 10 ? 'm10' : st === 8 ? 'mGone' : st >= 9 ? 'm8' : 'm7'
    return tree(start, [
      { id: 'm0', who: 'mime', text: "*is trapped in an invisible box. Notices JM. Points at a sign on the box. The sign is also invisible. It says, apparently, 'INFORMATION'.*",
        choices: [
          { text: "Do you know anything about PAX?", next: 'm0a', rel: 2 },
          { text: "(Mime being trapped in a box back at him.)", next: 'm0b', rel: 6, set: { mime_mimed_back: true } },
          { text: "Just say it, mate.", next: 'm0c', rel: -3 },
          { text: "What do you know about Zoé?", next: 'mZoe', if: (x) => done(x, 1) },
        ] },
      { id: 'mZoe', who: 'mime', text: (x) => "*mimes a heart. Holds it out to JM. Snaps it in two. Looks at the pieces, sad.* " +
          (done(x, 5) ? "*Then puts them back together, mimes a bicycle built for two, and pedals it, very pleased, with an invisible passenger.*" : "*Then shrugs: not yet.*"),
        result: 'bye' },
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

      { id: 'mGone', who: 'mime', text: "*sees JM's face. Stops miming for a whole second. Then: mimes a woman riding off with something very heavy and very shiny. Mimes a wrench. Mimes a shopfront, a small one, with a sign. Points east, toward Belleville. Mimes the sign: BENALI CYCLES.*",
        choices: [
          { text: "She's at her mother's shop?", next: 'mGone1', rel: 3, set: { mime_pointed_benali: true } },
          { text: "I don't want to know.", next: 'mGone2' },
        ] },
      { id: 'mGone1', who: 'mime', text: "*nods. Mimes a heart, snapped in two. Then, slowly, mimes a bicycle built for two. Leaves the back seat empty. Looks at JM. Waits.*", result: 'bye' },
      { id: 'mGone2', who: 'mime', text: "*mimes JM's heart. It is in an invisible box. The box is very small. He taps it, gently, and mimes: it's ok to open it.*", result: 'bye' },

      { id: 'm8', who: 'mime', text: "*mimes riding a bicycle. A golden one. Mimes four policemen on Segways chasing it. Mimes a woman riding away with it, and a man left standing. Then mimes her riding back, without it. Mimes applause. Mimes being moved by his own applause.*",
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
          { text: "Mime us. Me and Zoé.", next: 'm10c', rel: 3 },
        ] },
      { id: 'm10a', who: 'mime', text: "*mimes a very long contract. Points at a clause. The clause says: ONE WORD. Mimes a union lawyer.*", result: 'bye' },
      { id: 'm10c', who: 'mime', text: "*mimes a tandem. Two riders. The one in front is fast and rude; he mimes her rolling her eyes perfectly. The one behind is smug. Both are smiling. He wipes an invisible tear and charges JM an invisible euro for it.*", result: 'bye' },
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
    "❤️💔🚲🚲",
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
          { text: "Mamie, you knew Zoé's mother?", next: 'j2zoe', rel: 2 },
        ] },
      { id: 'j2zoe', who: 'josette', text: "Nadia Benali. Best hands in Belleville. She trued a wheel for me in 1998 while I was being chased, and didn't ask a single question. That girl has her hands. And her silences. Biscuit?",
        choices: [
          { text: "How do I get past the silences, Mamie?", next: 'j2zoe1', rel: 3 },
          { text: "I'm not trying to get past anything.", next: 'j2zoe2' },
        ] },
      { id: 'j2zoe1', who: 'josette', text: "Like any good job, poussin. You case it first: what she loves, when she's tired, where she keeps the spare key. You never force the lock. You wait until it opens for you. And you always, always bring a biscuit.", result: 'bye' },
      { id: 'j2zoe2', who: 'josette', text: "Of course not. And I didn't steal the Élysée teapot, it 'came with me'. Eat your biscuit, mon poussin. Your ears have gone pink.", result: 'bye' },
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

      { id: 'j8', who: 'josette', text: (x) => done(x, 9)
          ? "She came back to you, poussin. Nadia's girl. I knew she would. The good ones always come back to the scene of the crime. That's how they get caught. Lovely."
          : "Sit down, poussin. Mamie's made tea. No biscuits today, it's not a biscuit day. Nadia's shop in Belleville is drowning, and that girl has been holding it up alone with her two hands. A good thief never steals without a reason, mon poussin. Do the sum yourself.",
        choices: [
          { text: "She could have told me.", next: 'j8a', rel: 3 },
          { text: "What do I do, Mamie?", next: 'j8b', rel: 5 },
          { text: "It's fine. C'est la vie.", next: 'j8c' },
        ] },
      { id: 'j8a', who: 'josette', text: "Of course she could. And I could have told your grandfather I stole his bicycle the night we met. I told him on our fortieth anniversary. Some confessions need a getaway car, poussin.", result: 'bye' },
      { id: 'j8b', who: 'josette', text: "What any good thief does after a job goes wrong, poussin. You go back for your partner. You never, ever leave your partner. That's the only rule I've never broken. Well. Twice. But I went back both times.", result: 'bye' },
      { id: 'j8c', who: 'josette', text: "Don't you 'c'est la vie' your Mamie, mon poussin. I was there when you said it at your ban. You said it with your mouth and your eyes said something else. Your eyes are saying it now.", result: 'bye' },

      { id: 'j10', who: 'josette', text: "You saved the bicycles, poussin. Now, I've made a tarte tatin and I've changed my will. You get the tarte. The fourteen hundred bicycles in the cellar go to the nation.",
        choices: [
          { text: "Fourteen HUNDRED?", next: 'j10a' },
          { text: "Can I have the tarte now?", next: 'j10b', rel: 3 },
          { text: "Thank you for the tandem, Mamie.", next: 'j10c', rel: 5 },
        ] },
      { id: 'j10c', who: 'josette', text: (x) => "That tandem, poussin, I stole it in 1969 from a couple on their honeymoon. They walked home holding hands. Best thing that ever happened to them, they wrote to say so. " +
          (rel(x, 'zoe') > 30 ? "Now it's yours and Zoé's. Keep it. Nadia would be so pleased. Bring the girl for tea." : "Keep it. Even when you bicker. Especially then."), result: 'bye' },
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
    "Saw you and the Benali girl on the quai. Poussin. You were smiling. I almost called the police, I didn't recognise you",
    "Love is like a getaway, poussin: plan it carefully, then trust the person on the other bike",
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
          { text: "Have you seen Zoé? The courier?", next: 'k3z' },
        ] },
      { id: 'k3z', who: 'kevin', text: "Your WIFE? Buddy! The girl with the green bike who yells at you? She went that way! Or that way! She's so fast! Linda and I fight like that too. That's how you know it's REAL. How long you two been married?",
        choices: [
          { text: "We're not married, Kevin.", next: 'k3z1', rel: 1 },
          { text: "...Seven years. Belgium.", next: 'k3z2', rel: 3, set: { kevin_married_lie: true } },
        ] },
      { id: 'k3z1', who: 'kevin', text: "Ohhh, ENGAGED. Got it. The French take their time! Linda made me wait four years. I proposed at an Applebee's. You should propose at the Lover Museum. It's romantic! It's got LOVER in it!", result: 'bye' },
      { id: 'k3z2', who: 'kevin', text: "SEVEN YEARS! In BELGIUM! Is that like a waffle thing? Buddy, that's beautiful. I'm gonna tell Linda. She's gonna cry. Then she's gonna ask why I don't yell at her more.", result: 'bye' },
      { id: 'k3a', who: 'kevin', text: "The LOO-ver! Like a bathroom! Got it! Here's a tip for YOU, buddy: never order 'a coke' at a café. Order 'oon Coca'. They LOVE that. They love it so much they charge you nine euros.", result: 'bye' },
      { id: 'k3b', who: 'kevin', text: "Wow. I did NOT know she was thinking. That explains the smile. She's got a plan. Respect, lady.", result: 'bye' },
      { id: 'k3c', who: 'kevin', text: "BOTH?! You're a genius! This is why I love Europe — they let you just DO things! Here, have three bucks. Is that a lot here? Don't tell me.", result: 'bye' },

      { id: 'kAgain', who: 'kevin', text: (x) => "BUDDY! I've been to the Champs-Uh-Lees, the Noter Dame, AND the Arc de Tree-OMF! " +
          (x.stats.bikesStolen > 3 ? "Also every time I see you, you're on a different bike! You must be RICH! Or a bike guy! A bike influencer!" : "And I got lost at every single one! Best trip ever!"),
        choices: [
          { text: "Need directions, Kevin?", next: 'kA1', rel: 2 },
          { text: "Kevin, it's 'Champs-Élysées'.", next: 'kA2', rel: 1 },
          { text: "Got any tips?", next: 'kA3' },
          { text: "Any marriage advice, Kevin?", next: 'kA4', rel: 2, if: (x) => done(x, 3) },
        ] },
      { id: 'kA4', who: 'kevin', text: "For you and the missus? Buddy. Two words: date night. Linda and I do Olive Garden every Thursday. Take her somewhere nice. The Shomps-Elisa. Or Mont-Martree. Or that bridge with all the locks! I put a lock on it! Then I lost the key! Then I lost the bridge!", result: 'bye' },
      { id: 'kA1', who: 'kevin', text: "Always! I'm trying to find Mont-Martree. Is it a mountain? My Fitbit said I climbed it twice but I think I was in the same stairwell.", result: 'bye' },
      { id: 'kA2', who: 'kevin', text: "Shomp-zay-lee-ZAY. Shom-ZELLY-zay. Chomps! Elise! ...You know what, I'm gonna call it 'the big street'. The French love that.", result: 'bye' },
      { id: 'kA3', who: 'kevin', text: "Pro tip: if you say 'merci' really LOUD, you get a discount. Didn't work yet. But I believe in it. Also: the Seine is not a swimming pool. Learned that one yesterday.", result: 'bye' },

      { id: 'k9', who: 'kevin', text: "CRITICAL MASS, BABY! I rode a bike! Me! Kevin! I did not know Paris had so many bikes! Or that a bike has TWO brakes! I learned that at the bottom of Mont-Martree!",
        choices: [
          { text: "You were great out there, Kevin.", next: 'k9a', rel: 5 },
          { text: "Are you hurt?", next: 'k9b' },
        ] },
      { id: 'k9a', who: 'kevin', text: "I'm gonna tell everyone in Ohio. Well, Dayton. Well, my wife. She's gonna say 'Kevin, you said you were going to the Lover'. And I'll say: Linda. I WAS the Lover. Of FREEDOM. Also I saw you and your wife at the front! So glad you two made up! Marriage, right?!", result: 'bye' },
      { id: 'k9b', who: 'kevin', text: "Nope! A very nice old lady caught me! She also took my bike! And my watch! And she gave me a cookie! What a city!", result: 'bye' },

      { id: 'k10', who: 'kevin', text: "Buddy, I'm going home tomorrow. I came for a week. I've been here four months. I don't know how to get to the airport. I've never known how to get anywhere.",
        choices: [
          { text: "Charles de Gaulle. RER B. I'll take you.", next: 'k10a', rel: 6 },
          { text: "Stay, Kevin. Paris needs you.", next: 'k10b', rel: 4, set: { kevin_stays: true } },
          { text: "Zoé says goodbye.", next: 'k10c', rel: 3 },
        ] },
      { id: 'k10a', who: 'kevin', text: "Charles DE GALL! The guy from the history! Is he gonna be there?! Buddy, I'll miss you. You're my best French friend. You're my only French friend. You're the only person who answered me.", result: 'bye' },
      { id: 'k10c', who: 'kevin', text: "Your WIFE? Buddy, she's the best. She told me the airport is 'that way, forever'. Very romantic people, you two. Name a kid Kevin. Or a bike. I'm not picky.", result: 'bye' },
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
    "saw your wife!! she called me 'ohio' and stole my fries. what a woman. you're a lucky guy buddy",
    "[blurry photo of you and the courier girl] ANNIVERSARY PIC!! sending to Linda",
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
          { text: "Got anything for... matters of the heart?", next: 'dLove', if: (x) => storyStage(x) >= 3 },
        ] },
      { id: 'dLove', who: 'doc', text: "Psst. Love potion. Ancient recipe. One shot. (€8) *Disclaimer: this love potion is an espresso. It has always been an espresso. It will not make anyone love you. It will make you brave enough to say something stupid at speed, which, statistically, is how most love begins. Do not give to couriers; they are already too fast. Side effects: honesty, palpitations, a sudden urge to say 'c'est la vie' and not mean it.*",
        choices: [
          { text: "One love potion. (€8)", next: 'dLove1', money: -8, rel: 3, set: { doc_bought: true, doc_love_potion: true } },
          { text: "That's an espresso, Doc.", next: 'dLove2' },
        ] },
      { id: 'dLove1', who: 'doc', text: "Down in one. Now go. Tell her. *Pharmacie Dopage accepts no responsibility for what you tell her, how she reacts, or the wedding.*", result: 'bought' },
      { id: 'dLove2', who: 'doc', text: "It's an espresso WITH INTENT. *Intent not included.*", result: 'bye' },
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
          { text: "Another love potion.", next: 'dLove', if: (x) => storyStage(x) >= 3 },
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
    "Zoé came back. Bought one love potion. For you, she said. Then drank it herself. *Potion is espresso. Espresso is non-refundable.*",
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
