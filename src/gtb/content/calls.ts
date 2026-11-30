import type { NpcId, SpeakerLook } from '../api.ts'

/** a caller who is not one of the cast: a look for the subtitle */
export type Caller = NpcId | SpeakerLook

export interface PhoneCall {
  id: string
  /** who rings */
  from: Caller
  /** missions that must be passed first (ids) */
  after?: string[]
  /** this mission must NOT be passed yet (the call belongs before it) */
  before?: string
  /** 'any' (default): also mid-mission, while riding to a destination with no timer — so it must not ask the player to go anywhere else or do anything; 'free': only in free roam */
  when?: 'any' | 'free'
  /** the exchange, in order: 'them' is the caller, 'jm' the player. 2–5 lines, each under ~140 characters (a riding subtitle) */
  lines: Array<['them' | 'jm', string]>
  /** a job: the GPS is set to this side mission's start afterwards (only for 'free' calls; the mission must exist and its requires must be implied by `after`) */
  offer?: string
  /** a small payout said in the lines (e.g. a radio quiz win) */
  reward?: { money?: number; respect?: number }
  /** may come again (default once per save) */
  repeat?: boolean
  /** who picks up: JM (default) or Zoé when she is the one riding; the 'jm' lines are then hers */
  to?: 'jm' | 'zoe'
}

const BOULANGERIE: SpeakerLook = { name: 'Madame Dupuis', colour: '#c98a3c', emoji: '🥖' }
const DENTIST: SpeakerLook = { name: 'Cabinet Dr Molaire', colour: '#4aa3c7', emoji: '🦷' }
const EX: SpeakerLook = { name: 'Chloé (ex)', colour: '#c75a8a', emoji: '💔' }
const TROT: SpeakerLook = { name: 'Trottinette.ai', colour: '#19c37d', emoji: '🛴' }
const RADIO: SpeakerLook = { name: 'Radio Baguette', colour: '#e0a526', emoji: '📻' }
const POMME: SpeakerLook = { name: 'Pomme Assistant', colour: '#9aa0a6', emoji: '🍏' }
const COMMUNE: SpeakerLook = { name: 'Commune de Gravel-sur-Meuse', colour: '#7a8c5a', emoji: '🥄' }
const MAMAN: SpeakerLook = { name: 'Maman', colour: '#d9778a', emoji: '👩' }
const VELIB: SpeakerLook = { name: "Enquête Vélib'", colour: '#e2574c', emoji: '📋' }

export const PHONE_CALLS: PhoneCall[] = [
  // ------------------------------------------------------------------ the opening (before story2)
  {
    id: 'open-gerard-croissant', from: 'gerard', before: 'story2', when: 'any',
    lines: [
      ['them', "Neveu! It is Tonton! I am ringing just to hear you ring. Are you riding? Is the bike happy?"],
      ['jm', 'Tonton, I left the station nine minutes ago.'],
      ['them', 'And already you are a man of Paris again! I bought two croissants. One is for you. One is also for you.'],
      ['jm', "C'est la vie. I'm on my way."],
    ],
  },
  {
    id: 'open-gerard-sign', from: 'gerard', before: 'story2', when: 'any',
    lines: [
      ['them', 'My little derailleur! I have repainted the sign. Now it says Pièces & Rêves & Café. We have no café.'],
      ['jm', 'Then why does it say café?'],
      ['them', 'Optimism, neveu. The coffee machine arrives Thursday. Possibly a Thursday.'],
    ],
  },
  {
    id: 'open-wrong-boulangerie', from: BOULANGERIE, before: 'story2', when: 'any', repeat: true,
    lines: [
      ['them', "Allô, la boulangerie? I would like twelve baguettes tradition, well-baked, for the wedding."],
      ['jm', "Madame, this is a man on a bicycle."],
      ['them', "Then you will deliver them on a bicycle. That is what a baguette wants."],
      ['jm', 'I am hanging up with great respect.'],
    ],
  },
  {
    id: 'open-wrong-dentist', from: DENTIST, before: 'story2', when: 'any', repeat: true,
    lines: [
      ['them', "Cabinet Molaire, rappel: Monsieur Pédale, your appointment is in ten minutes."],
      ['jm', 'I am not Monsieur Pédale. Well. I am. But I have no appointment.'],
      ['them', 'You booked in 2019. Seven years of cavities are waiting for you. They have names now.'],
      ['jm', 'Tell them I am cycling.'],
    ],
  },
  {
    id: 'open-wrong-ex', from: EX, before: 'story2', when: 'any', repeat: true,
    lines: [
      ['them', "Matthieu? It's me. I just wanted to say I'm not over, hm. Wait. Is this not Matthieu?"],
      ['jm', 'This is a number that has been in Belgium. It remembers nothing.'],
      ['them', 'Oh no. Please forget I called. Also please tell Matthieu I am over him. Not over. Tell him a little.'],
    ],
  },
  {
    id: 'open-trot-spam', from: TROT, before: 'story2', when: 'any', repeat: true,
    lines: [
      ['them', "Hi! This is a pre-recorded human at Trottinette.ai: reimagining the last 400 metres of your life."],
      ['jm', 'I am on a bicycle.'],
      ['them', "That is a legacy mobility paradigm, and we respect it. Press one to disrupt. Press two to be disrupted."],
      ['jm', 'I am pressing three. It is the sound of my phone going in my pocket.'],
    ],
  },
  {
    id: 'open-trot-survey', from: TROT, before: 'story2', when: 'any',
    lines: [
      ['them', "Quick one: how many pedals does a future need? Hint: the answer is zero, and it charges at night."],
      ['jm', 'Two. The answer is two.'],
      ['them', "Fascinating. We have logged you as 'resistant, calves prominent'. Welcome to Paris, JM."],
      ['jm', 'I never told you my name.'],
    ],
  },
  {
    id: 'open-radio-quiz', from: RADIO, before: 'story2', when: 'any',
    reward: { money: 15 },
    lines: [
      ["them", "Radio Baguette, you're live! Question for fifteen euros: what is the capital of France?"],
      ['jm', 'Paris.'],
      ['them', "Incroyable! Fifteen euros to our caller on the bicycle. We heard the bell. We always hear the bell."],
      ['jm', 'Merci. That is the most Paris has ever paid me for knowing it.'],
    ],
  },
  {
    id: 'open-radio-quiz-2', from: RADIO, before: 'story2', when: 'any',
    reward: { money: 20 },
    lines: [
      ["them", "Radio Baguette, you're live! Twenty euros if you can name one cheese. Just one. Take your time. Not much."],
      ['jm', 'Roquefort.'],
      ['them', 'Correct! Twenty euros! Our lines are open to anyone who has ever eaten something.'],
      ['jm', "C'est la vie. Pay it to the bike."],
    ],
  },
  {
    id: 'open-pomme', from: POMME, before: 'story2', when: 'any',
    lines: [
      ["them", "Hi JM! I noticed you are moving at 24 km/h. Would you like to move at 24 km/h with music?"],
      ['jm', 'No.'],
      ["them", "Great choice! I have added 'No' to your favourites. Also I called you. Was that you calling me?"],
    ],
  },
  {
    id: 'open-commune-spoon', from: COMMUNE, before: 'story2', when: 'any',
    lines: [
      ["them", "Jean-Michel, la Commune. We hold the vote tonight. You took the communal spoon. The big wooden one."],
      ['jm', 'It was a tool of freedom, and also I was hungry.'],
      ['them', "Seven years of lentils shared, and you leave with the spoon. Post it back. Or we send Wim."],
      ['jm', "Not Wim. I'll think about it."],
    ],
  },
  {
    id: 'open-maman', from: MAMAN, before: 'story2', when: 'any',
    lines: [
      ['them', "Jean-Michel! I read there is a cycling in Paris. You are not doing the cycling?"],
      ['jm', "Maman. I am the cycling."],
      ['them', 'Wear the helmet. And a scarf. Not the yellow one, they will think you are a hero of the Tour.'],
      ['jm', 'I was a hero of the Tour. Sort of. The back half.'],
    ],
  },
  {
    id: 'open-velib-survey', from: VELIB, before: 'story2', when: 'any', repeat: true,
    lines: [
      ["them", "Bonjour! A short survey on your Vélib' experience. On a scale from one to five, how satisfied are you?"],
      ['jm', 'I am riding my own bike.'],
      ['them', "A five, thank you. You may now choose a free coffee from our partner, the coffee does not exist."],
    ],
  },

  // ------------------------------------------------------------------ later (after, mixed)
  {
    id: 'later-gerard-shipper', from: 'gerard', after: ['story2'], when: 'any',
    lines: [
      ['them', "Neveu, I heard you rode with the Benali girl. I have not asked. I have made a small banner."],
      ['jm', "Tonton, we were running from the police."],
      ['them', 'The best romances begin with a chase! Your aunt and I met over a stolen scooter. She is not my aunt. It is complicated.'],
    ],
  },
  {
    id: 'later-gerard-shop', from: 'gerard', after: ['story3'], when: 'any',
    lines: [
      ['them', "Little derailleur, a customer came in! He asked directions. I gave him a bell. It is progress."],
      ['jm', 'Did he buy the bell?'],
      ['them', 'He is thinking about it, with great emotion, in the street. I will chase him later.'],
    ],
  },
  {
    id: 'later-josette-advice', from: 'josette', after: ['story2'], when: 'any',
    lines: [
      ['them', "Mon petit, Mamie Josette. A heist and a romance are the same. Case the place, wait for the light, take the saddle."],
      ['jm', 'I am not sure that is how romance works.'],
      ['them', "That is why I have been married four times and arrested six. Eat something, chéri."],
    ],
  },
  {
    id: 'later-kevin-lost', from: 'kevin', after: ['story2'], when: 'any',
    lines: [
      ['them', "JM! Kevin from Ohio! I am standing in front of the, uh, the Lou-vray? The Lou-vrah? It is very big and pyramid."],
      ['jm', 'Kevin, you are in front of the Louvre.'],
      ['them', "Amazing! And how is your wife Zoe? She was so nice! Tell her the pastry is still in my pocket."],
      ['jm', "She is not my wife."],
    ],
  },
  {
    id: 'later-brigitte-cheese', from: 'brigitte', after: ['story3'], when: 'any',
    lines: [
      ['them', "Monsieur Pédale. A reminder, delivered cordially: everyone is a Brie until the weather turns."],
      ['jm', 'Is that a threat?'],
      ['them', 'It is a cheese. Like loyalty, it improves with a cave and an absence of questions. Bonne route.'],
    ],
  },
  {
    id: 'later-lenteur-couplet', from: 'lenteur', after: ['story4'], when: 'any',
    lines: [
      ['them', "Inspecteur Lenteur. Hear my verse: Ring your bell on time, and you will not need to rhyme."],
      ['jm', 'That does not rhyme.'],
      ['them', "It rhymes in my file. I have a file on you. It is not thick yet. It is, however, taller."],
    ],
  },
  {
    id: 'later-doc-whisper', from: 'doc', after: ['story3'], when: 'any',
    lines: [
      ['them', "*whispering* Is this a secure line? It is a line. I have a love potion. Not medical. Not a promise. Not legal."],
      ['jm', 'Is it espresso?'],
      ['them', 'It is a proprietary roast. Side effects include being awake, and wanting to call someone. Disclaimer follows.'],
    ],
  },
  {
    id: 'later-pax-ted', from: 'pax', after: ['story5'], when: 'any',
    lines: [
      ["them", "JM. Pierre-Alexandre. I have a vision: a Paris with zero friction. You, sadly, are friction."],
      ['jm', 'I am a man on a bicycle.'],
      ['them', "Exactly. A 0.5x rider. Zoé is a 10x. I am just saying: synergy has a door, and you are not in it."],
    ],
  },
  {
    id: 'later-pax-recruit', from: 'pax', after: ['story6'], when: 'any',
    lines: [
      ["them", "Quick thought for your Q4: bikes are a legacy product. Disrupt yourself. Scooters have a better cup holder."],
      ['jm', 'I am hanging up now.'],
      ['them', "That is a pivot. I respect pivots. I will be sending you a deck."],
    ],
  },
  {
    id: 'later-zoe-roast', from: 'zoe', after: ['story3'], when: 'any',
    lines: [
      ['them', 'you ride like someone who reads the instructions. and then ignores them. slowly.'],
      ['jm', 'Good morning to you too, Zoé.'],
      ['them', "it's afternoon. old people lose track. anyway. nothing. bye."],
    ],
  },
  {
    id: 'later-zoe-nothing', from: 'zoe', after: ['story5'], when: 'any',
    lines: [
      ['them', "pocket dial. ignore this. i don't have your number saved. i just know it by heart. it's a coincidence."],
      ['jm', 'That is not a coincidence, Zoé.'],
      ['them', "it's a very big coincidence. bye."],
    ],
  },
  {
    id: 'later-mime-box', from: 'mime', after: ['story7'], when: 'any',
    lines: [
      ['them', '*heavy breathing, then the sound of an invisible box being opened*'],
      ['jm', 'Is there anything inside?'],
      ['them', '*a long, meaningful silence. A very small invisible bow.*'],
    ],
  },
  {
    id: 'later-mime-wall', from: 'mime', after: ['story6'], when: 'any',
    lines: [
      ['them', '*the sound of a hand dragging slowly along an invisible wall*'],
      ['jm', 'You are trapped again.'],
      ['them', '*a tap. Then another tap. Then a tap that means the wall is a door now.*'],
    ],
  },
  {
    id: 'later-kevin-morning', from: 'kevin', after: ['story5'], when: 'any',
    lines: [
      ['them', "JM! You two are SO cute. I told the whole tour bus. They clapped. One guy cried. Maybe he was sunburned."],
      ['jm', 'We are just friends, Kevin.'],
      ['them', 'That is what my wife said at Niagara! We have three kids!'],
    ],
  },

  // ------------------------------------------------------------------ job offers (free roam)
  {
    id: 'job-gerard-baguette', from: 'gerard', after: ['story1'], when: 'free', offer: 'side-baguette-run',
    lines: [
      ['them', "Neveu! The baguettes are warm and nobody is here to eat them. A catastrophe of bread!"],
      ['jm', 'Tonton, what do you want?'],
      ['them', "Come to the shop and carry them before they go stale. I will pay! In pride, and also some euros."],
    ],
  },
  {
    id: 'job-josette-longcon', from: 'josette', after: ['story2'], when: 'free', offer: 'side-long-con',
    lines: [
      ['them', "Jean-Michel. Come by. I have a small thing. Not stealing, a long conversation with a bicycle."],
      ['jm', 'That sounds like stealing.'],
      ['them', 'It sounds like a patient romance with an unlocked frame. Bring your good calves.'],
    ],
  },
  {
    id: 'job-doc-stepapp', from: 'doc', after: ['story2'], when: 'free', offer: 'side3-step-app',
    lines: [
      ['them', "*whispering* I have made an app. It counts steps. You will not be taking steps. You will be taking pedals."],
      ['jm', 'Is it legal?'],
      ['them', 'It is an app. Terms and conditions apply, and then apply again. Come to the alley.'],
    ],
  },
  {
    id: 'job-kevin-brayden', from: 'kevin', after: ['story2'], when: 'free', offer: 'side3-hide-seek',
    lines: [
      ['them', "JM! Bad news! I lost my kid Brayden. He is eight. He is wearing a hat. It is a normal hat!"],
      ['jm', 'Where did you last see him?'],
      ['them', 'Somewhere with a lot of pigeons! Please come to the, uh, the place. The place with the bridge!'],
    ],
  },
  {
    id: 'job-doc-trial', from: 'doc', after: ['story3'], when: 'free', offer: 'side-clinical-trial',
    lines: [
      ['them', "*whispering* Monsieur JM. A clinical trial. Participants enjoy a free sandwich and no guarantees."],
      ['jm', 'What are the side effects?'],
      ['them', 'Speed. Mostly speed. Come to the alley and sign nothing.'],
    ],
  },
  {
    id: 'job-brigitte-cheese', from: 'brigitte', after: ['story3'], when: 'free', offer: 'side3-stealth-cheese',
    lines: [
      ['them', "Monsieur Pédale. A small matter of an aged Munster, which must travel unnoticed. It is pungent. It is also shy."],
      ['jm', 'How shy?'],
      ['them', "It prefers that no one smells it. Come to the fromagerie. We will discuss discretion over wine."],
    ],
  },
  {
    id: 'job-lenteur-camera', from: 'lenteur', after: ['story4'], when: 'free', offer: 'side3-speed-camera',
    lines: [
      ['them', "Inspecteur Lenteur, here. A speed camera has been malfunctioning. It keeps flashing at me. Report to the commissariat."],
      ['jm', 'Why me?'],
      ['them', "A rider who speeds in rhyme is a rider who is useful. Come, cyclist. Come, and flash."],
    ],
  },
  {
    id: 'job-josette-escort', from: 'josette', after: ['story3'], when: 'free', offer: 'side3-escort',
    lines: [
      ['them', "Chéri, Odette needs an escort. She is ninety-one, she has a tandem and no patience. I told her you are discreet."],
      ['jm', 'Am I discreet?'],
      ['them', 'No, but you are available. Come to my place, and bring a scarf.'],
    ],
  },
  {
    id: 'job-gerard-breakfast', from: 'gerard', after: ['story5'], when: 'free', offer: 'side3-breakfast-run',
    lines: [
      ['them', "Neveu, you must have the breakfast! You cannot court a girl with an empty stomach. I have a list."],
      ['jm', 'I am not courting anyone, Tonton.'],
      ['them', 'The list is long and delicious. Come to the shop, little derailleur. The croissants are listening.'],
    ],
  },
  {
    id: 'job-pax-beta', from: 'pax', after: ['story6'], when: 'free', offer: 'side-beta-test',
    lines: [
      ["them", "JM. Pierre-Alexandre. We are launching a beta and I want a 0.5x tester. For honesty."],
      ['jm', 'That is insulting.'],
      ['them', "It is a compliment with a clear methodology. Come to HQ. There will be kombucha and a small contract."],
    ],
  },

  // ------------------------------------------------------------------ the new systems, in character (free roam, early)
  {
    id: 'tut-gerard-crepe', from: 'gerard', after: ['story1'], before: 'story4', when: 'free',
    lines: [
      ['them', 'Neveu! The crêpe lady on the corner owes me a favour. Show her your face and a crêpe appears. Hot. Free is a strong word.'],
      ['jm', 'Free is not a strong word, Tonton, it is a price.'],
      ['them', 'Hungry cyclists are fast cyclists. Eat something and you will feel like a young man. A young man with jam on him.'],
    ],
  },
  {
    id: 'tut-gerard-gigs', from: 'gerard', after: ['story1'], when: 'free',
    lines: [
      ['them', 'My little derailleur, a man with a bell and a hat plays outside the cafés. Stop beside him. Ride well. The coins come.'],
      ['jm', 'So I am a busker now.'],
      ['them', 'You are a business. A busker is a business with a hat. Nobody tips a man who is merely lost.'],
    ],
  },
  {
    id: 'tut-josette-crowd', from: 'josette', after: ['story2'], before: 'story4', when: 'free',
    lines: [
      ['them', 'Chéri, the Brigade wants a man who runs. So do not run. Stop. Look at a menu. Become furniture.'],
      ['jm', 'Furniture. Among people?'],
      ['them', 'Four or five strangers, no officer near, and six patient seconds. In 1964 I became a lamppost for a whole afternoon.'],
    ],
  },
  {
    id: 'tut-josette-slow', from: 'josette', after: ['story2'], when: 'free',
    lines: [
      ['them', 'The loveliest getaway is the one nobody sees. Walk the bike. Whistle. A pigeon is more suspicious than you are.'],
      ['jm', 'I am being told to act like a pigeon.'],
      ['them', 'A confident pigeon. They never get arrested, chéri. Ask yourself why.'],
    ],
  },
  {
    id: 'tut-zoe-segments', from: 'zoe', after: ['story1'], before: 'story4', when: 'free',
    lines: [
      ['them', 'so the city has timed stretches now. little flags. i hold, like, eleven of them. i checked your times.'],
      ['jm', 'My times are fine.'],
      ['them', "your time on the quai one is a time you'd give a pensioner. a nice one. with a cane. i'm just saying: beat par, get a crown."],
    ],
  },
  {
    id: 'tut-zoe-kom', from: 'zoe', after: ['story1'], when: 'free',
    lines: [
      ['them', "every flag in the marais has my name on it. i didn't ask. the city just knows."],
      ['jm', 'Maybe I could take one.'],
      ['them', "sure. take one. i'll leave you the one with the cobbles. and the dog. nobody wants that one."],
    ],
  },
  {
    id: 'tut-kevin-sprint', from: 'kevin', after: ['story1'], before: 'story4', when: 'free',
    lines: [
      ['them', "JM! Buddy! My Strava says I'm in the bottom hunderd percent of Paris. Could you sprint one of those flag things for me?"],
      ['jm', 'It does not work like that, Kevin.'],
      ['them', "I'll tell everyone back in Ohio it was me. They'll believe it. They believed the Eiffel Tower is in Texas."],
    ],
  },
  {
    id: 'tut-doc-slipstream', from: 'doc', after: ['story2'], before: 'story5', when: 'free',
    lines: [
      ['them', '*whispers* Aerodynamics are a conspiracy. Ride close behind a bus. The air gets tired and lets you through.'],
      ['jm', 'Is that safe?'],
      ['them', 'I am not a doctor. I am also not responsible. Both statements are legally framed. Mind the exhaust, it is mostly vitamins.'],
    ],
  },
  {
    id: 'tut-lenteur-nearmiss', from: 'lenteur', after: ['story1'], before: 'story4', when: 'free',
    lines: [
      ['them', 'Citizen Jean-Michel. My men report near misses. A near miss is a hit that lacked the courage to commit.'],
      ['jm', 'Nobody was hit.'],
      ['them', 'A cyclist who passes close, will soon pass the Brigade post. Thank you. I wrote that. In the car. At a red light.'],
    ],
  },
  {
    id: 'tut-lenteur-fines', from: 'lenteur', after: ['story2'], when: 'free',
    lines: [
      ['them', 'A warning, Jean-Michel: the Brigade has stars for you. One star, a glance. Two, a whistle. Five, a helicopter, and I love it.'],
      ['jm', 'You love the helicopter.'],
      ['them', 'It has a cup holder. Ride lawfully and the sky stays empty. Ride otherwise, and I will wave.'],
    ],
  },
  {
    id: 'tut-boss-courier', from: 'brigitte', after: ['story2'], before: 'story5', when: 'free',
    lines: [
      ['them', 'Monsieur Jean-Michel. The house takes small deliveries now. A parcel, a cheese, a signature. Tip well, tip fast.'],
      ['jm', 'A courier job, Madame?'],
      ['them', 'A courier, yes. Like Camembert: bounded, aromatic, and best delivered before it runs. Ask at any café.'],
    ],
  },
  {
    id: 'tut-boss-brigade-tip', from: 'brigitte', after: ['story3'], before: 'story6', when: 'free',
    lines: [
      ['them', 'A word to the wise. The Brigade smells a fugitive like a good Brie: slowly, then everywhere.'],
      ['jm', 'So what do I do?'],
      ['them', 'Be aged. Be quiet. Stand among people who are doing nothing and do it beautifully.'],
    ],
  },

  // ------------------------------------------------------------------ mid and late ambient life
  {
    id: 'mid-gerard-kebab', from: 'gerard', after: ['story3'], when: 'any',
    lines: [
      ['them', 'Neveu! I have been to the kebab man by the shop. He says the cheese lady wants us both in a photo. For the wall!'],
      ['jm', 'What wall?'],
      ['them', 'The wall of people who owe her. It is a very warm wall. I am in the corner.'],
    ],
  },
  {
    id: 'mid-josette-pigeons', from: 'josette', after: ['story4'], when: 'any',
    lines: [
      ['them', "Chéri, I saw the inspector's new bell inspection. The man wore a monocle. I stole the monocle. It was easy."],
      ['jm', 'Why would you want a monocle?'],
      ['them', "I don't. I wanted to be able to say I had. At my age it is called a collection."],
    ],
  },
  {
    id: 'mid-zoe-bench', from: 'zoe', after: ['story4'], when: 'any',
    lines: [
      ['them', "the commissariat's coffee is a war crime. they gave me a cup and a form. i signed the form with the cup."],
      ['jm', 'Are you okay?'],
      ['them', 'obviously. i was told by a professional that i am a menace. i framed it. unrelated: thanks for the bell route.'],
    ],
  },
  {
    id: 'mid-kevin-seine', from: 'kevin', after: ['story4'], when: 'any',
    lines: [
      ['them', "JM! I walked the whole river! It's long and wet! A guy on a boat sold me a rose and a sandwich. Same guy."],
      ['jm', 'Where are you now, Kevin?'],
      ['them', "A big church with a gift shop. Notre Dame? Notre Dame. And you and Zoé are making it official, right? Great church for it."],
    ],
  },
  {
    id: 'mid-doc-smoke', from: 'doc', after: ['story5'], when: 'any',
    lines: [
      ['them', '*whispers* After the quay, a rider stopped by my back door. Radiant. Terrified. I sold her a smoothie and a pamphlet.'],
      ['jm', 'Was it Zoé?'],
      ['them', 'I cannot confirm the smoothie. The pamphlet was about love. Mostly its side effects.'],
    ],
  },
  {
    id: 'mid-lenteur-ode', from: 'lenteur', after: ['story5'], when: 'any',
    lines: [
      ['them', 'Citizen, I composed a new verse: "A ringing bell is a sin, when you ride a bike and not a limousine."'],
      ['jm', 'That does not scan.'],
      ['them', 'It scans in my heart. In my heart it also has a drum solo. Do not ride near the Marais tonight. Or do.'],
    ],
  },
  {
    id: 'mid-brigitte-aged', from: 'brigitte', after: ['story6'], when: 'any',
    lines: [
      ['them', 'Monsieur Jean-Michel. Some friendships are Comté: patient, firm, with holes where the truth gets out.'],
      ['jm', 'I do not know what that means.'],
      ['them', 'It means call her. Or I will send a very small cheese. With a very large note.'],
    ],
  },
  {
    id: 'mid-gerard-sad', from: 'gerard', after: ['story7'], when: 'any',
    lines: [
      ['them', 'Neveu. The shop is quiet. I have been polishing the same wrench since morning. It is very clean. It is the cleanest wrench.'],
      ['jm', 'Tonton, I am coming by.'],
      ['them', 'No, no! Ride. Be useful. I will say nothing. Only this: I made a second croissant. In case.'],
    ],
  },
  {
    id: 'late-zoe-text', from: 'zoe', after: ['story8'], when: 'any',
    lines: [
      ['them', "i'm not calling. this is a call, but it's not me calling. it's a butt-dial. i'm saying nothing."],
      ['jm', 'I can hear you saying nothing.'],
      ['them', 'then you can hear it stop. ok. it stopped. bye.'],
    ],
  },
  {
    id: 'late-josette-heist', from: 'josette', after: ['story8'], when: 'any',
    lines: [
      ['them', "Chéri, in 1968 I lost a bicycle to someone I trusted. I stole it back. Then I let her keep it. Think about the second part."],
      ['jm', 'Is that your advice?'],
      ['them', 'My advice is: ride. My other advice is the second part. Come for tea, bring a tool.'],
    ],
  },
  {
    id: 'late-kevin-banner', from: 'kevin', after: ['story9'], when: 'any',
    lines: [
      ['them', "JM! We're making banners for the Critical Mass! Mine says 'BIKES NOT BIKES'. I think I mean 'BIKES NOT SCOOTERS'."],
      ['jm', 'Fix the first word, Kevin.'],
      ['them', "No, it's good. It confuses them. The scooter guys stopped to read it. Three of them. They're still there."],
    ],
  },

  // ------------------------------------------------------------------ spam and wrong numbers (repeatable)
  {
    id: 'spam-trot-loyalty', from: TROT, when: 'any', repeat: true,
    lines: [
      ['them', "Hi! You rode 0 of our scooters this month. As a loyalty reward, we are lowering your loyalty score to match."],
      ['jm', 'That is not a reward.'],
      ['them', 'Rate this call 1 to 5. Or 6. Our scale is disrupted.'],
    ],
  },
  {
    id: 'spam-dating-velo', from: { name: 'Pédale-Love', colour: '#e0457b', emoji: '💘' }, when: 'any', repeat: true,
    lines: [
      ['them', 'Pédale-Love! 14 cyclists near you want to match on gear ratio. Swipe right if you also hate cars.'],
      ['jm', "I'm mid-ride."],
      ['them', 'So is Claudine. 2.3 km. She likes bells and long hills. You have one match: yourself.'],
    ],
  },
  {
    id: 'spam-mairie-pothole', from: { name: "Mairie · Allô Nids-de-Poule", colour: '#6c7a89', emoji: '🕳️' }, when: 'any', repeat: true,
    lines: [
      ['them', "Bonjour, Allô Nids-de-Poule. Our records show YOU reported a pothole at 14 rue Oberkampf. Could you describe it?"],
      ['jm', 'Round. Deep. Recently a bike.'],
      ['them', 'Merci. We have forwarded it to the Department of Holes. They will call in 4 to 9 years.'],
    ],
  },
  {
    id: 'spam-radio-bells', from: RADIO, when: 'any', repeat: true,
    lines: [
      ['them', "Radio Baguette phone-in! Today's topic: cyclists' bells. Gérard from Créteil, you're live. Too loud or not loud enough?"],
      ['jm', "Sorry, wrong number. I'm on a bike."],
      ['them', 'Bold! Gérard says "ding" and hangs up. We go to a ding. Thank you, JM. A caller, a bell, a very lively morning.'],
    ],
  },
  {
    id: 'spam-assurance', from: { name: 'Assur-Mon-Vélo', colour: '#3b6fb0', emoji: '☂️' }, when: 'any', repeat: true,
    lines: [
      ['them', 'Do you have a bicycle? Are you in a street? Congratulations: you are eligible to be insured against the street.'],
      ['jm', 'The street is not covered?'],
      ['them', 'Only if it starts it. We call that "the street clause". It is on page 41, in a font we love.'],
    ],
  },
  {
    id: 'spam-pizza-wrong', from: { name: 'Chez Luigi (probablement)', colour: '#c84b31', emoji: '🍕' }, when: 'any', repeat: true,
    lines: [
      ['them', 'Allô, one margherita, one four-cheese, one for the dog, to rue de la Paix. Name is Lenteur. Like "slowly".'],
      ['jm', 'You have the wrong number.'],
      ['them', 'The dog will be disappointed. The dog is a large dog. Please advise.'],
    ],
  },
  {
    id: 'spam-vet-pigeon', from: { name: 'Clinique Vétérinaire Pigeon', colour: '#7f8fa6', emoji: '🕊️' }, when: 'any', repeat: true,
    lines: [
      ['them', 'We are calling about Gustave. He was on your handlebars Tuesday. He would like to file for custody.'],
      ['jm', 'I have never met a Gustave.'],
      ['them', 'Gustave says otherwise. Gustave is a pigeon. We take the pigeon at his word.'],
    ],
  },
  {
    id: 'spam-gym', from: { name: 'FitParis Premium', colour: '#d6a21e', emoji: '🏋️' }, when: 'any', repeat: true,
    lines: [
      ['them', "Hello! We noticed you ride up many hills. Would you like to pay to ride up nothing, indoors, in a room that smells of feet?"],
      ['jm', 'I like the hills.'],
      ['them', 'Of course. Our "Hill Simulation" is ninety euros a month. The hill is a rug.'],
    ],
  },
]
