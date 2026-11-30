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
]
