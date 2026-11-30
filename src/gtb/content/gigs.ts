/** GTB street gigs: who offers them and what they say (core/gigs.ts runs them). Comic voice, French sprinkled, no profanity. */
import type { SpeakerLook } from '../api.ts'

export const GIG_KINDS = ['parcel', 'pickpocket', 'lost', 'photo', 'slipstream', 'sprint'] as const
export type GigKind = typeof GIG_KINDS[number]

export interface GigGiver {
  look: SpeakerLook
  /** said (blocking) when the rider talks to them; the Deal / Not now choices follow */
  offer: string[]
  /** said as a subtitle at the end */
  win: string[]
  fail: string[]
  /** lost: what is lost (its marker look) and what the rider says on finding it */
  item?: SpeakerLook
  found?: string[]
}

const g = (name: string, colour: string, emoji: string): SpeakerLook => ({ name, colour, emoji })

export const GIVERS: Record<GigKind, GigGiver[]> = {
  parcel: [
    { look: g('Monsieur Crémier', '#f6e58d', '🧀'), offer: ['Allez, cycliste! This parcel is a Camembert and it is ripening as we speak. Deliver it fast, or Paris will smell it before you do.', 'A little parcel for a customer. Do not shake it. Do not sniff it. Be quick!'], win: ['Livré! The customer weeps with joy. Or it might be the Camembert.', 'Parfait! Delivered while still only mildly smelly.'], fail: ['Too late. The parcel has now developed opinions.', 'Trop lent! The customer has gone to the supermarket. Quelle horreur.'] },
    { look: g('Monsieur Pâtisserie', '#ff9ff3', '🥐'), offer: ['Cher ami, a box of éclairs must reach a birthday before the candles melt. You, with the legs. Go!', 'These macarons are worth more than your bike. Ride gently, but very, very fast.'], win: ['Bravo! The éclairs arrived with their dignity intact.', 'Delivered! The birthday boy is already sticky. Perfect.'], fail: ['The candles melted. The birthday became a barbecue.', 'Late! The macarons have retired to a nicer bike.'] },
    { look: g('Fleuriste Odile', '#ff6b81', '💐'), offer: ['Roses for a lover who is, shall we say, very nearly forgiving. Hurry, before she changes her mind!', 'A bouquet must arrive in minutes, not hours. L\'amour waits for no cyclist.'], win: ['Magnifique! He is forgiven. You are tipped.', 'Roses delivered. Romance saved, one pedal at a time.'], fail: ['Too slow. The roses wilted, and so did the romance.', 'She had already gone to her mother\'s. Oh la la.'] },
  ],
  pickpocket: [
    { look: g('Mamie Ginette', '#c8d6e5', '👵'), offer: ['Au voleur! A bandit took my handbag, with my reading glasses and a very good saucisson! After him, young man!', 'That rascal on the bike snatched my sac! Catch him and I shall bake you something dreadful!'], win: ['Mon sac! You are a hero! Here, a little something.', 'Ginette kisses both your cheeks twice. Sacré courage!'], fail: ['He is gone. Ginette sighs and shares her last saucisson with a pigeon.', 'Too far away now. The bandit toasts you with a baguette.'] },
    { look: g('Touriste Brad', '#74b9ff', '🧢'), offer: ['Hey man, a guy just took my fanny pack! Everything I own is in it, including my Eiffel Tower magnet!', 'Oh no, my camera bag! That guy! The one in the stripy top! Seriously?!'], win: ['You got it! Dude, you are the real Tour de France!', 'My magnet! Incroyable! I mean, incredible!'], fail: ['He got away. Brad will describe this to everyone at home. Twice.', 'Gone. Brad buys a new magnet and a lesson about Paris.'] },
  ],
  lost: [
    { look: g('Petit Louis', '#ffa502', '🧒'), item: g('Biscotte the dog', '#d6a461', '🐕'), offer: ['S\'il vous plaît, monsieur! My dog Biscotte ran off. He is small, brown and thinks he is a lion. Please find him!', 'Biscotte slipped his lead! He likes bells, baguettes and being chased. Can you find him?'], found: ['Biscotte! He is delighted. He tries to eat your tyre. Take him back!'], win: ['Biscotte! Merci, merci! He loves you. He loves the bike more.', 'Louis hugs the dog. The dog hugs your ankle. Beautiful.'], fail: ['Too long. Louis found him himself, in a boulangerie.', 'Biscotte wandered back alone, smug.'] },
    { look: g('Madame Chapeau', '#a29bfe', '👒'), item: g('Lost hat', '#a29bfe', '👒'), offer: ['Mon chapeau! The wind took it, and it is the only hat my husband ever complimented. It flew that way!', 'Could you fetch my hat? It is large, purple and very dramatic. It was blown away by a rude breeze.'], found: ['The hat! Slightly trampled, wildly dramatic. Bring it back!'], win: ['Mon chapeau! Il est parfait! Just a few footprints. Merci!', 'She puts it on at once. A pigeon applauds.'], fail: ['Too late. A busker took the hat and is now very elegant.', 'The hat has joined a parade. She wishes it well.'] },
    { look: g('Tourist Mum', '#55efc4', '👩‍👧'), item: g('Lost kid', '#fdcb6e', '🧒'), offer: ['Help! My little Jasper wandered off to look at a pigeon! Small, yellow raincoat! He is probably fine! Please find him!', 'Have you seen a boy in a yellow raincoat? He went to follow a very interesting pigeon!'], found: ['Jasper! He has made friends with the pigeon. He agrees to be walked back, for a ride on the bike.'], win: ['Jasper! Oh, merci! He wants to be a cyclist now. God help us.', 'Reunited! The pigeon feels a bit left out.'], fail: ['Jasper found his own way back. With ice cream. From a stranger. Mon Dieu.', 'Too slow. A kind policeman brought him back. Awkward.'] },
  ],
  photo: [
    { look: g('Influenceuse Chloé', '#fd79a8', '🤳'), offer: ['Salut! I need a b-roll of a cyclist stopping at the viewpoint, totally casual, for my followers. Be there, stay very still for three seconds. Aesthetic!', 'Quick favour: ride to the view and stand there, pensive. I will frame it from afar with drone vibes.'], win: ['Magnifique! 4,000 likes already. Here is your cut, ça va?', 'Gorgeous! You look like a poster for something expensive.'], fail: ['You missed the golden hour. It is now merely hour.', 'Too slow. The light has moved on, like my ex.'] },
    { look: g('Photographe Henri', '#b2bec3', '📷'), offer: ['Monsieur, I am shooting "L\'homme et la bicyclette". There is a wonderful vantage point. Stop there, three seconds, do not blink. Genius!', 'A cyclist at rest, in front of the city. A cliché, but a beautiful one. Go and stand there.'], win: ['Superbe! Pure art. Here, your fee. Do not tell the others.', 'The shutter clicks. A masterpiece, or at least a postcard.'], fail: ['The light is gone. Henri sulks beautifully.', 'You moved. Art is cruel.'] },
  ],
  slipstream: [
    { look: g('Pro cycliste', '#ffd32a', '🚴'), offer: ['Eh, amateur. I am going to ride at a serious pace. Stay on my wheel, six to fifteen metres, for thirty seconds, and I might respect you.', 'Je suis un pro. Draft behind me and we shall see what your legs are made of. Not too close, I bite.'], win: ['Pas mal! For an amateur, you sit on a wheel quite well. Here.', 'You held the wheel! The pro nods. That is the highest honour.'], fail: ['Lâché! You dropped off the back like a wet baguette.', 'You lost the wheel. The pro does not look back, which is worse.'] },
    { look: g('Maillot jaune', '#f9ca24', '🏆'), offer: ['You there! Sit in my slipstream, thirty seconds, six to fifteen metres back. I need a witness for my ego.', 'Stay on my wheel and I shall tell you about my glory days. Thirty seconds, no closer, no further.'], win: ['Bravo! You may tell people you rode with me.', 'You held on! We shall speak of this at the café.'], fail: ['Off the back! Do take the lift next time.', 'Too far, too slow. Mon dieu, this is why I ride alone.'] },
  ],
  sprint: [
    { look: g('Coursière Zazie', '#ff4757', '🛵'), offer: ['Eh, papy! Race you to that spot ahead! Two hundred and fifty metres. Loser buys croissants. Ready?', 'I bet you cannot beat me to the end of that road. Money says no. Trois, deux, un...'], win: ['Tu m\'as battue! Wow. Here, your winnings. I will be back.', 'You beat me! Don\'t get used to it, grand-père.'], fail: ['Haha! Too slow, vieux. Buy me croissants.', 'Beaten by a courier on a delivery bike. Pense à ta retraite.'] },
    { look: g('Livreur Mehdi', '#ffa502', '📦'), offer: ['You think you are fast? Ride to that spot ahead of me and I pay. Tricky, with a hundred kilos of pizza.', 'Hey cyclist, a friendly dare: first to the spot ahead. No brakes, no mercy, un peu de politesse.'], win: ['Respect! Fastest legs on this street. Here.', 'You win! I will blame the pizza.'], fail: ['Pizza beats bicycle! Better luck next time.', 'Too slow! Mehdi grins and vanishes.'] },
  ],
}

/** shown when the rider says Not now / the offer lapses */
export const NOT_NOW: string[] = ['Pas grave, another time!', 'D\'accord, d\'accord. Au revoir!', 'Bon. The offer expires like milk.']
