// shop_names_sf.hpp — San Francisco: names for the shops whose sign would say only what they sell ("Cleaners", "Realty"). Invented, by place: the same spot always gives the same name.
//   nameAt(lat, lon, trade, label)   the name (and in Chinatown its characters) for a front nobody knows. No name comes twice within 500 m, without any memory: the ground is a grid of K x K
//                                    numbered cells over and over, each number one name, so that the same number is K cells away. Within a cell the spot itself (3.5 m squares, 4 m in Chinatown: smaller than any
//                                    front) adds a first name, a word or a character: two fronts side by side never share. No neighbour is asked, so the order the tiles load in does not matter.
//   Namer                           what the signs of a tile ask (signs.hpp build): the witty names first (these lists and shop_names_wit.hpp), then those of the quarter, nameAt and parisAt only at the end
//   christen(index)                  the listed places whose name is only their trade (pois::Poi::sign), the witty names first, looking 500 m round
// In a pattern % is a family or a person, @ something of the city or of the neighbourhood.
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "pois.hpp"
#include "shop_names_wit.hpp"

namespace geo {
namespace shop_names_sf {
using List = std::vector<std::string>;
constexpr double APART = 500, CELL = 14, WIT_CELL = 20, ZH_CELL = 20; constexpr int K = 37, WIT_K = 26, ZH_K = 26;   // (K - 1) * CELL > APART, for each
struct Name { std::string text, han; };
struct Trade { List patterns, wits; const char* noun; const char* han; const char* es; };   // noun, han: for Chinatown; es: the Mission's word

inline const List& people() { static const List v{"Abruzzo","Achterberg","Adeyemi","Alvarado","Amador","Andrade","Aquino","Arslan","Baptiste","Barrientos","Bautista","Begley","Bertolucci","Bhatt","Brannigan","Calloway","Carmody","Castellanos","Chaudhry","Cho","Cordero","Crowley","Dang","Delacroix","Delaney","Desai","Dimakis","Doyle","Dragović","Duarte","Eklund","Escobedo","Espinoza","Farrell","Feng","Ferreira","Finnegan","Fonseca","Gallo","Garabedian","Ghazarian","Gilhooly","Goldfarb","Gomes","Grabowski","Guerrero","Haddad","Halvorsen","Hashimoto","Hennessy","Hoang","Hovsepian","Huynh","Ibarra","Iyer","Jankowski","Kaminski","Kapoor","Karimi","Kealoha","Kowalczyk","Kwan","Lagomarsino","Lindqvist","Lombardo","Luong","Mahoney","Malhotra","Mancini","Marchetti","McGillicuddy","Medeiros","Mendoza","Mercado","Mikhailov","Moreno","Nakashima","Nasser","Novak","Nwosu","Okafor","Olmstead","Orozco","Ota","Pacheco","Papadakis","Pellegrino","Petrov","Phan","Quintero","Rafferty","Rahimi","Ramos","Reyes","Romanov","Rosales","Rubinstein","Salazar","Santos","Sarkisian","Schultheiss","Shapiro","Silveira","Sokolov","Sorensen","Suleiman","Tagliaferri","Takeda","Tesfaye","Tran","Tupou","Ulrich","Valdez","Vance","Villanueva","Vukić","Weatherby","Yamamoto","Yilmaz","Zamora","Zelaya","Zhou"}; return v; }
inline const List& local() { static const List v{"Foghorn","Fogline","Karl the Fog","Gray July","Marine Layer","Low Cloud","Second Sweater","Drizzle","Sunbreak","Microclimate","Westerly","Gull","Sea Lion","Pelican","Barnacle","Bull Kelp","Sand Dollar","Dungeness","Low Tide","High Tide","King Tide","Breakwater","Driftwood","Lantern","Ferry Bell","Buoy","Anchor","Tugboat","Windward","Leeward","Switchback","Steep Street","Seventeen Percent","Top of the Hill","Bottom of the Hill","Wrong Hill","Second Hill","Parking Brake","Curbed Wheels","Hillside","Stairway","One-Way","Double Parked","Last Stop","Transfer","Owl Bus","Cable & Grip","Turntable","Trolley Wire","Streetcar","Bay Window","Corner Turret","Fire Escape","Walk-Up","In-Law Unit","Painted Lady","Gingerbread","Redwood","Cypress","Eucalyptus","Wild Parrot","Coyote","Raccoon","Hummingbird","Nasturtium","Poppy","Jade Plant","Fuchsia","Sourdough","Forty-Niner","Seven Hills","Forty-Seven Hills","Seven by Seven","Little Quake","Aftershock","Fault Line","Bedrock","Landfill","Sand Dune","Two Bridges","South Tower","Far Side","Outer Lands","Avenues","Golden Hour","Blue Hour","Early Fog","Evening Fog","Morning Bell","Burn-Off","Clear by Noon","Sweater Weather","Bent Cypress","Lighthouse","Old Pier","Sea Wall","Shipwright","Sail Loft","Rope Walk","Lucky Penny","Rent Control","Good Neighbor","Late Ferry","Slow Bus","Third Gear","Granny Gear","Wet Bench","Leaky Skylight","Bus Shelter","Crosswind","Chimney Pot","Tide Pool","Night Heron","Plum Blossom","Garden Snail","Paper Kite","Tin Roof","Salt Box","Green Flash","Blue Door","Brass Rail","Corner Lamp"}; return v; }

struct Hood { const char* key; double lat, lon, r; };
inline const std::vector<Hood>& hoods() { static const std::vector<Hood> v{{"chinatown", 37.7945, -122.4070, 330}, {"northbeach", 37.8005, -122.4095, 480}, {"japantown", 37.7853, -122.4297, 330}, {"castro", 37.7615, -122.4350, 480}, {"haight", 37.7695, -122.4470, 620},
  {"mission", 37.7535, -122.4165, 1000}, {"mission", 37.7630, -122.4190, 520}, {"beach", 37.7570, -122.5040, 1700}, {"marina", 37.8000, -122.4370, 700}}; return v; }
inline const List& hoodPeople(const std::string& h) { static const std::map<std::string, List> m{
  {"mission", {"Lupita","Don Chuy","Doña Carmen","Tía Meche","Los Primos","Rosalba","Don Beto","Doña Elvia","Las Comadres","Tío Nacho","Marisol","Don Ramiro","Abuela Chela","Los Cuates","Xiomara","Don Goyo","Doña Tencha","Yolanda","Los Hermanos Rivas","Maribel","Don Fito","Nena","Los Tres Primos","Doña Lichita","Chabela","Don Memo","La Güera","El Güero","Socorro","Doña Queta"}},
  {"northbeach", {"Nonna Pia","Zio Beppe","Fratelli Bruno","Rossella","Zia Carmela","Gianfranco","Bacigalupo","Figone","Santucci","Fratelli Orsi","Zio Nino","Costanza","Pietro & Pia","Ghirardi","Scarpelli","Tarantella","Nonno Aldo","Luisella","Boccaccio","Parodi","Canepa","Zia Assunta","Fratelli Vanni","Devincenzi","Mariuccia","Ottavio","Gemma","Campanile","Trombetta","Zio Sal"}},
  {"japantown", {"Morita","Kobayashi","Hanako","Fujikawa","Okamura","Sakai","Nishida","Kiyomi","Uchida","Matsuda","Arai","Haruki","Miyake","Sugimoto","Ishii","Kuroda","Tamiko","Ogawa","Shimizu","Noguchi","Yoshiko","Kitagawa","Hamada","Endo","Iwata"}}};
  static const List none; const auto i = m.find(h); return i == m.end() ? none : i->second; }
inline const List& hoodLocal(const std::string& h) { static const std::map<std::string, List> m{
  {"mission", {"La Neblina","El Colibrí","La Esquina","El Mural","La Palmera","El Sol de la 24","La Paloma","El Nopal","La Loma","El Papalote","La Sirena","El Gallito","La Bugambilia","El Tranvía","La Estrella","El Faro","La Calaca","El Corazón","La Guayaba","El Zócalo","La Golondrina","El Jacal","La Rosa Mística","El Quetzal"}},
  {"northbeach", {"Bocce Court","Bell Tower","Two Steeples","Accordion","Espresso Hour","Bella Nebbia","Il Gabbiano","La Collina","Opera Box","Beat Poet","Telegraph Goat","Parrot Steps","La Barca","Mezzanotte","Piazza","Tre Scalini","Il Tram","Buon Vento","Lanterna","La Sirena"}},
  {"japantown", {"Sakura","Kiri","Tsuru","Maneki","Kaze","Hoshi","Momiji","Umi","Koi","Origami","Peace Plaza","Five Tiers","Taiko","Matsu","Tanuki","Ume","Kitsune","Lantern Row","Hinode","Suzume"}},
  {"castro", {"Rainbow Crossing","Glitter Hill","Leather & Lace","Disco Nap","Marquee","Second Husband","Fabulous","Drag Brunch","Mustache","Pink Triangle Park","Big Flag","Sequin","Chosen Family","Tea Dance","High Heel","Good Judy","Harness","Feather Boa","Curtain Call","Sunny Side"}},
  {"haight", {"Tie-Dye","Paisley","Purple Bus","Incense","Patchouli","Third Eye","Sitar","Love Bead","Ashbury Cat","Panhandle","Bell-Bottom","Cosmic","Lava Lamp","Mellow","Flower Child","Tambourine","Karma","Wah-Wah","Far Out","Sunflower"}},
  {"beach", {"Dune","N-Judah","Offshore","Wetsuit","Rip Current","Snowy Plover","Beach Fire","Sloat","Great Highway","Windmill","Foam","Salt Air","Sandy Socks","Playland","Last Avenue","End of the Line","Swell","Sea Fig","Long Board","Outerlands Fog"}},
  {"marina", {"Yacht Rock","Spinnaker","Jogger","Rotunda","Regatta","Swan Lagoon","Green Lawn","Crissy","Stroller","Liquefaction","Bow & Stern","Kite","Halyard","Small Dog","Boathouse","Jib","Golden Retriever","Marina Bell","Regatta Row","Telltale"}}};
  static const List none; const auto i = m.find(h); return i == m.end() ? none : i->second; }

/** by the word the sign would have shown */
inline const std::map<std::string, Trade>& trades() { static const std::map<std::string, Trade> m{
{"Hair Salon", {{"Salon %","% Hair Studio","% & Daughters Hair","@ Hair","@ Salon","The @ Cut","Hair by %","@ Blowout Bar","% Hair Parlor","@ Shear Works","Studio %","@ Locks"}, {"Hair Today","Bangs & Regrets","The Mane Hill","Frizz Ahead","Fogproof Hair","Curl Up & Dye Happy","Shear Drop","A Cut Above Sea Level","The Humid Hour","Roots & Rent","Split Ends Meet","Permanent Wave","Karl's Hairdresser","Blow Dry County"}, "Beauty Salon", "", "Salón"}},
{"Nails", {{"% Nails","@ Nails","@ Nail Bar","Nails by %","% Nail Parlor","@ Polish","The @ Manicure","% & Sisters Nails","@ Nail Studio","@ Lacquer","% Nail Room","@ Cuticle Club"}, {"Ten Little Hills","Hammer & Nails (No Hammer)","File Under Fabulous","Tip Top Tips","Second Coat","Chip Happens","Polished Off","The Tenth Finger","Nail Biters Anonymous","Hands Down","Tough As","Coat Check","Nailed It on the Hill","Wet Paint"}, "Nails", "", "Uñas"}},
{"Barber Shop", {{"%'s Barber Shop","% & Sons Barbers","@ Barbers","@ Barber Shop","The @ Barber","% Barbering Co.","% the Barber","@ Clip Joint","@ Shave Parlor","% Cuts","Old Man %'s","@ Fades"}, {"A Little Off the Hill","Close Shave on Clay","Hot Towel Hall","Lather & Fog","The Third Chair","Sideburns","Just the Neck","Comb Over Here","The Short Side","Beard Permit","Clip Clop","Two Chairs No Waiting","Sit Still","The Talking Barber"}, "Barbers", "", "Barbería"}},
{"Alterations", {{"% Alterations","% the Tailor","@ Tailoring","@ Alterations","% & Daughter Tailors","@ Needle & Thread","% Hem & Mend","@ Stitch Shop","The @ Seam","% Custom Tailors","@ Mending","% Sewing Room"}, {"So It Seams","Taking It In","Letting It Out","The Hem of the Bay","Pins & Needles","On the Mend","Sew What","A Stitch in Fog","Zipper Emergency","Loose Threads","Button Up It's July","Cut from the Same","The Inseam","Darn It"}, "Tailor", "", "Sastrería"}},
{"Shoe Repair", {{"% Shoe Repair","% & Son Cobblers","@ Shoe Repair","@ Cobbler","The @ Heel","% Boot & Shoe","@ Sole Service","% Leather Works","@ Resoling","@ Boot Shop","Old %'s Shoe Hospital","@ Last & Awl"}, {"Hills Ate My Heels","Sole Survivor","Saving Soles Since Tuesday","Well Heeled","The Uphill Boot","Down at Heel","Tongue & Lace","Worn on the Outside","The Last Cobbler","Both Feet","Heel Thyself","Soles of the Bay","Walked Here","Left Shoe First"}, "Shoe Repair", "", "Zapatería"}},
{"Gifts", {{"@ Gifts","% Gifts & Sundries","@ Curios","The @ Gift Shop","@ Cards & Gifts","% Variety","@ Trinkets","% & Aunt Gifts","@ Novelties","@ Paper & Ribbon","% Emporium","@ Keepsakes"}, {"You Shouldn't Have","Last Minute Aunt","Something for Your Mother","Not Another Candle","Small Useless Things","Wrapped Already","The Forgotten Birthday","It's the Thought","Regift & Co.","Oh You Remembered","Things with Bridges on Them","Card Included","The Third Mug","Housewarmers"}, "Gifts", "禮品", "Regalos"}},
{"Hardware", {{"% Hardware","% & Sons Hardware","@ Hardware","@ Tool & Supply","%'s Nuts & Bolts","@ Lock & Key","% Paint & Hardware","@ Fix-It","The @ Hammer","% Building Supply","@ Household","@ Screw & Nail"}, {"Quake & Bake Hardware","One More Trip","Righty Tighty","The Odd Screw","Strap Your Water Heater","Measure Twice","Landlord Special","Duct & Cover","The Missing Washer","It Was Like That","Studs Found Here","Level on a Hill","Three Kinds of Tape","The Right Bit"}, "Hardware", "", "Ferretería"}},
{"Flowers", {{"% Flowers","% & Daughters Florist","@ Flowers","@ Florist","The @ Bouquet","@ Blooms","% Flower Stand","@ Petal & Stem","% Garden & Floral","@ Bunches","@ Rose Shop","@ Greenhouse"}, {"Sorry Again Flowers","Stems from a Misunderstanding","The Late Bloomer","Forget-Me-Fog","Thorn Free","Petal Uphill","Wilt Thou","Bud's Cousin","Daisy Chain of Events","Fresh Cut Wednesday","Dirt & Roses","The Apology Bunch","Vase Not Included","Lilies of the Alley"}, "Flowers", "花", "Florería"}},
{"Frames", {{"% Frames","% Framing Co.","@ Frame Shop","@ Framing","The @ Frame","% & Partner Framers","@ Mat & Moulding","@ Picture Framing","% Custom Frames","@ Glass & Frame","@ Gilders","% Frameworks"}, {"I Was Framed","A Little to the Left","Hung Straight on a Hill","The Crooked Picture","Edges","Four Corners Framing","Diploma & Dog","Under Glass","Matted & Mounted","The Whole Picture","Earthquake Wire Included","Nice Border","Hang in There","Square Enough"}, "Frames", "", "Marcos"}},
{"Restaurant", {{"%'s Kitchen","% & Daughters","The @ Table","@ Kitchen","@ Grill","@ Supper Club","Cafe %","% Family Restaurant","@ Diner","@ Eating House","Chez %","The @ Spoon","@ Oyster & Chop","Mama %'s","@ Dining Room"}, {"Second Helping","The Good Booth","Elbows on the Table","Soup of the Fog","Party of One","The Wobbly Table","Table by the Heater","Bring a Sweater","Burnt Ends of the Earth","The Long Wait","Plate Tectonics","Steep & Hungry","Order the Fish","Leftovers Tomorrow","Crab Season","Extra Napkins"}, "Restaurant", "餐館", "Fonda"}},
{"Sandwiches", {{"%'s Sandwiches","% & Sons Deli","@ Sandwiches","@ Deli","The @ Sub","@ Hoagie House","% Delicatessen","@ Lunch Counter","@ Rolls & Rye","The @ Hero","% Sandwich Shop","@ Bread & Filling"}, {"Dutch Crunch Time","Hold the Mayor","The Club Sandwich Club","Pickle on the Side","Crusts On","Between Two Hills","Lettuce Pray","Half Now Half Later","The Leaning Reuben","Toasted Obviously","Rye Not","Everything On It","The Desk Lunch","Mustard Point"}, "Sandwiches", "", "Tortas"}},
{"Burgers", {{"%'s Burgers","@ Burgers","@ Burger Stand","The @ Patty","% Bros. Burgers","@ Char-Grill","@ Shake & Fry","% Drive-Up","@ Griddle","@ Burger Bar","Big %'s","@ Smash & Fry"}, {"Bun Intended","The Uphill Burger","Smashed on Purpose","Fog & Fries","Double Parked Double","Medium Rare Sunshine","Patty Hearth","Ketchup Fault","Napkins Required","Burger of the Bay","Holy Griddle","Grilled Suspect","The Flat Top","Shake Table"}, "Burgers", "", "Hamburguesas"}},
{"Market", {{"% Market","% Bros. Market","@ Market","@ Corner Store","%'s Corner","@ Food Mart","@ Provisions","% & Family Grocery","The @ Pantry","@ Superette","@ Mini Mart","% Food Center"}, {"Out of Oat Milk","The Corner of Something","Two Bags Please","Open Later Than You","Ice & Avocados","Cat on the Counter Market","Milk Run","The Nearest Lemon","Exact Change","Forgot the Eggs","Up the Block","Beer Bread Batteries","Uphill Groceries","The Good Bananas"}, "Market", "雜貨", "Mercado"}},
{"Groceries", {{"% Groceries","% & Sons Grocers","@ Grocery","@ Grocers","% Fine Foods","@ Dry Goods","The @ Larder","@ General Store","% Food Co.","@ Bulk & Bin","@ Neighborhood Grocery","% International Foods"}, {"The Shopping List","Carried It Uphill","Beans Etcetera","Aisle Three of Three","Paper or Paper","The Full Shelf","Rice Rice Lentil","Second Shelf Down","The Bottomless Tote","Ripe by Thursday","Pantry Raid","A Pinch of Everything","The Jar Department","Small Cart"}, "Grocery", "雜貨", "Abarrotes"}},
{"Produce", {{"% Produce","% & Sons Fruit","@ Produce","@ Fruit Stand","@ Greens","The @ Orchard","% Fruit & Vegetable","@ Farm Stand","@ Roots & Leaves","%'s Vegetables","@ Harvest","@ Citrus"}, {"Lettuce In","Artichoke Hold","The Bruised Peach","Squeeze Gently","Romaine Calm","Peas & Quiet","Kale Force Winds","Plum Tuckered","Beet It","Thumping Melons","Too Many Zucchini","Fig Deal","The Honest Tomato","Turnip Anyway"}, "Produce", "水果", "Frutería"}},
{"Cleaners", {{"% Cleaners","% & Daughter Cleaners","@ Cleaners","@ Wet & Dry Cleaners","% Dry Cleaning","@ Press & Fold","The @ Press","@ Garment Care","% Valet Cleaners","@ Steam Cleaners","@ Shirt Laundry","% One-Hour Cleaners"}, {"Spotless Reputation","The Stain Remains Unnamed","Pressing Matters","Fog Out Cleaners","Red Wine Emergency","No Starch No Opinion","Ready Thursday","Lost Button Cleaners","Clean Slate Street","The Ironing Is Over","Collar & Cuff","Out Out Spot","Soup on Tie","Creases Welcome"}, "Cleaners", "洗衣", "Tintorería"}},
{"Laundry", {{"% Laundry","% Hand Laundry","@ Laundry","@ Wash House","@ Suds","The @ Hamper","@ Wash & Fold","% Family Laundry","@ Rinse Room","@ Soap & Water","The @ Clothesline","% Linen Service"}, {"The Other Sock","Suds & Duds","Tumble Dry Hill","Never Dries Outside","Whites & Regrets","Permanent Press Club","Delicates Only Sometimes","Spin City Limits","The Lint Trap","Fluff Piece","Soak It In","Warm Towels Now","Cold Cold Rinse","Airing Dirty Linen"}, "Laundry", "洗衣", "Lavandería"}},
{"Coin Laundry", {{"% Coin Laundry","% Coin-Op","@ Coin Laundry","@ Coin Wash","@ Launderette","The @ Quarter","@ Wash-O-Mat","@ Self-Serve Wash","%'s Washateria","@ Spin","@ Bubble Wash","@ Dryers & Change"}, {"Quarters Please","Forty Minutes of Peace","Socks Go In","The Change Machine","Load Bearing","Wash Dry Wait","Bring Your Own Soap","Third Dryer's the Good One","Lost & Tumbled","Heavy Load","The Spin Cycle Path","Last Wash at Nine","Somebody's Shirt","Laundry & Gossip"}, "Coin Laundry", "洗衣", "Lavandería Automática"}},
{"Coffee", {{"% Coffee","% & Sons Roasters","@ Coffee","@ Roasters","@ Coffee Bar","The @ Cup","@ Espresso","@ Drip","% Coffee House","@ Grounds","@ Bean & Leaf","The @ Percolator"}, {"Grounds for Appeal","The Uphill Latte","Fog Cutter Coffee","Brewed Awakening-ish","No Wifi Just Weather","The Slow Pour","Decaf Is a Rumor","Third Cup","Spill Point","Bitter & Sweater","Before We Speak","Cortado Avenue","The Steep Climb","Half Caf Whole Hill"}, "Coffee", "", "Cafetería"}},
{"Cafe", {{"Cafe %","% Cafe","@ Cafe","The @ Cafe","@ Tea & Toast","@ Bakery Cafe","Little % Cafe","@ Luncheonette","@ Coffee & Pie","% Tearoom","@ Breakfast Room","@ Counter"}, {"Window Seat Cafe","Two Eggs & a View","Toast of the Town","Cafe Overcast","The Late Riser","One More Refill","The Reading Table","Muffin Top of the Hill","Cafe Cardigan","The Warm Side","Crumbs","Jam Session","Cafe Not Yet","Soft Boiled"}, "Cafe", "茶", "Café"}},
{"Cocktails", {{"%'s","% & %'s Bar","The @","@ Tavern","@ Lounge","@ Cocktail Bar","%'s Saloon","@ Taproom","The @ Room","@ Public House","The Drunken @","@ Alehouse"}, {"The Second Round","Last Call for July","The Soggy Coaster","Fog & Tonic","The Tilted Stool","Ice Plant","One for the Hill","Sensible Coats","The Dim View","Nobody's Local","The Wet Umbrella","Jukebox Jury Duty","The Long Way Home","Olive or Twist"}, "Lounge", "酒", "Cantina"}},
{"Insurance", {{"% Insurance","% & % Insurance","@ Insurance","@ Mutual","% Agency","@ Casualty & Fire","% Family Insurance","@ Home & Auto","@ Assurance","The @ Policy","% & Sons Underwriters","@ Quake & Flood"}, {"Just in Case","Shaky Ground Insurance","The Fine Print","Knock on Wood","Better Safe Mutual","Acts of Fog","Rolled Downhill Auto","What Are the Odds","Belt & Suspenders","Other Driver's Fault","When Not If","Umbrella Policy","The Big One Agency","Deductible & Daughters"}, "Insurance", "", "Seguros"}},
{"Tax Service", {{"% Tax Service","% & % Tax","@ Tax","@ Bookkeeping","% Accounting","@ Tax & Notary","The @ Ledger","% Tax & Immigration","@ Returns","%, Enrolled Agent","@ Accountancy","% Bookkeepers"}, {"Shoebox of Receipts","April Is Coming","Deduct Season","The Honest Column","Many Happy Returns","Audit This","Carry the One","The Fourteenth of April","Home Office Maybe","Net of Everything","Dependents Welcome","Taxing Matters","Rounding Up","Is It Deductible"}, "Tax Service", "", "Impuestos"}},
{"Realty", {{"% Realty","% & % Realty","@ Realty","@ Properties","% Real Estate","@ Homes","The @ Key","% Property Management","@ Flats & Houses","@ Brokers","% & Daughters Real Estate","@ Leasing"}, {"Million Dollar Garage","Peekaboo View Realty","Cozy Means Small","Fixer Upper Homes","Room for a Bicycle","Partial Bridge View","Original Details","Steps to Everything","Charming Realty Allegedly","Over Asking","Sunny Side Realty","The Third Bedroom Is a Closet","Location Thrice","As Is Properties"}, "Realty", "", "Bienes Raíces"}},
{"Liquors", {{"% Liquors","% Bros. Liquors","@ Liquors","@ Bottle Shop","%'s Spirits","@ Beer & Ice","The @ Bottle","@ Liquor & Deli","@ Package Store","% Beverage","@ Wine & Liquor","@ Jug Shop"}, {"The Brown Bag","Ice Cold Fog","Proof of Hill","Bottle Neck","Good Spirits Only","The Top Shelf","Corked & Carried","Cheap Red Good Mood","High Proof Low Clouds","Neighbor's Gin","The Last Six-Pack","Bitters & Sons","Two Limes","Bring a Bottle"}, "Liquors", "酒", "Licores"}},
{"Wine & Spirits", {{"% Wines","% & Daughters Wine","@ Wine Shop","@ Cellars","@ Vintners","The @ Cork","@ Wine & Spirits","% Wine Merchants","@ Bottles","The @ Barrel","@ Grape & Grain","% Cellar"}, {"Notes of Fog","The Second Glass","Under Twenty Dollars","Legs & Tannins","Pour Decisions","Vine & Punishment","It Needs to Breathe","The Patient Bottle","House Red","Pinot Envy-ish","Cork Dorks","Screwtop & Proud","The Dry Hill","A Nice One to Bring"}, "Wine & Spirits", "酒", "Vinos"}},
{"Gallery", {{"% Gallery","Galerie %","@ Gallery","@ Contemporary","@ Fine Art","% & % Projects","The @ Wall","@ Print Room","% Fine Prints","@ Editions","@ Art Space","Studio @"}, {"My Kid Could","White Wall Black Coffee","Untitled (Gallery)","Price on Request","Free Wine Thursdays","Mostly Bridges","The Quiet Room","Fog Study No. 9","Ask About the Chair","Do Touch","Gallery of Maybe","Hung Over Sofa","Oil & Weather","Please Step Back"}, "Gallery", "", "Galería"}},
{"Books", {{"% Books","% & % Booksellers","@ Books","@ Used Books","The @ Page","@ Bookshop","% Rare Books","@ Paperbacks","@ Book Nook","The @ Shelf","% & Cat Books","@ Stories"}, {"The Unread Pile","Dog-Eared","One More Chapter","Spine & Punishment","Foxed & Loved","Plot Hole Books","Rainy Day Reader","The Overdue Return","Marginalia","Good Bones Used Books","The Long Paragraph","Borrowed Never Returned","Tall Tales Steep Stairs","Footnote"}, "Books", "書", "Librería"}},
{"Bakery", {{"% Bakery","% & Daughters Bakery","@ Bakery","@ Bread Co.","The @ Loaf","@ Bakehouse","% Pastry","@ Cakes","@ Flour & Salt","The @ Oven","@ Morning Buns","% Panadería"}, {"Loaf Handles","Proof Positive","The Early Crumb","Rise & Whine","Butter Late","Knead to Know","Half a Dozen Reasons","Crust Fund","Starter Home Bakery","Day Old Half Price","The Flaky Neighbor","Dough Re Mi","Warm at Six","Batch of Fog"}, "Bakery", "餅家", "Panadería"}},
{"Pizza", {{"%'s Pizza","% Bros. Pizza","@ Pizza","@ Slice","The @ Pie","@ Pizzeria","Big %'s Pizza","@ Pizza Kitchen","@ Brick Oven","% & Son Pizza","@ Pie Shop","Little % Pizza"}, {"A Slice of Hill","Upper Crust Lower Rent","Pie in the Fog","The Folded Slice","Extra Cheese District","Cold for Breakfast","The Leaning Slice","Dough or Die","Thirty Minutes or Fog","Pepperoni Peak","No Pineapple No Judgment","Two Toppings","Hot Box","The Last Slice"}, "Pizza", "", "Pizzería"}},
{"Taqueria", {{"Taqueria %","Taqueria @","Tacos %","%'s Tacos","@ Tacos","Taqueria Los %","@ Burritos","Antojitos %","@ Taco Counter","Cocina %","@ Tortas & Tacos","El Rincón de %"}, {"Con Todo","Salsa Verde Hill","Dos Servilletas","Taqueria La Neblina Fría","Extra Guac Extra Rent","El Burrito Imposible","Taqueria Otra Más","Foil & Fortune","Super Con Queso","La Última Tortilla","Taqueria Cuesta Arriba","Pico de Hill","Chips Gratis","Horchata Nights"}, "Taqueria", "", "Taquería"}},
{"Smoke Shop", {{"% Smoke Shop","@ Smoke Shop","@ Tobacco","% Cigars","The @ Pipe","@ Smokes & Papers","% & Son Tobacconist","@ Humidor","@ Vapor","The @ Lighter","@ Smoke & Gift","%'s Pipes"}, {"Where There's","Mostly Fog Actually","Smoke Signals Hill","The Borrowed Lighter","Quit Tomorrow","Up in It","Second Wind Smokes","The Last Match","Puff Piece","Cough & Co.","Ash & Bay","The Rolling Hills","Got a Light","Blow Over Here"}, "Smoke Shop", "", "Tabaquería"}},
{"Pharmacy", {{"% Pharmacy","% & Sons Druggists","@ Pharmacy","@ Drugs","@ Apothecary","The @ Remedy","% Drug Co.","@ Chemists","@ Family Pharmacy","% Prescriptions","@ Medicine Shop","The @ Tonic"}, {"Take Two","With Food Pharmacy","Bitter Pill & Sons","The Spoonful","Feel Better Drugs","Sniffles","Common Cold Comfort","Twice Daily","Shake Well","Side Effects May Vary","The Cough Drop","Childproof Cap","Ask Your Pharmacist","Bedside Table"}, "Pharmacy", "藥材", "Farmacia"}},
{"Dim Sum", {{"% Garden","House of %","@ Dumpling House","% Noodle House","@ Noodles","New % Restaurant","@ Seafood Restaurant","% BBQ & Rice","@ Tea House","The @ Wok","% Kitchen","@ Hot Pot"}, {"Lucky Eight Dumplings","Fog City Wonton","The Lazy Susan","Double Happiness on the Hill","Soup Dumpling Weather","Jade Rice Bowl","The Red Stool","One More Basket","Long Life Noodles","Golden Teapot","Chopstick Alley","The Round Table","Ginger & Scallion","Steam & Bamboo"}, "Restaurant", "酒家", "Restaurante"}}};
  return m; }
inline const Trade* tradeOf(const std::string& trade, const std::string& label) {
  static const std::map<std::string, std::string> same{{"Salon", "Hair Salon"}, {"Bar", "Cocktails"}, {"Liquor", "Liquors"}, {"Laundromat", "Coin Laundry"}, {"Deli", "Sandwiches"}, {"Shop", "Gifts"}};
  const auto s = same.find(label); const auto i = trades().find(trade == "chinese" ? "Dim Sum" : s == same.end() ? label : s->second); return i == trades().end() ? nullptr : &i->second;
}
inline std::string put(std::string p, const std::string& who, const std::string& other) {
  const bool person = p.find('%') != std::string::npos; size_t a = p.find(person ? '%' : '@'); p.replace(a, 1, who);
  if (person) if (const size_t b = p.find('%', a + who.size()); b != std::string::npos) p.replace(b, 1, other);
  if (p.compare(0, 8, "The The ") == 0) p.erase(0, 4); if (const size_t d = p.find("'s's"); d != std::string::npos) p.erase(d, 2); if (p.compare(0, 4, "The ") == 0 && p.find("'s ") != std::string::npos && p.compare(4, who.size(), who) == 0) p.erase(0, 4);
  return p;
}
inline const std::array<std::string, 16>& given() { static const std::array<std::string, 16> v{"", "Ada ", "Bo ", "Cy ", "Dot ", "Eve ", "Flo ", "Gus ", "Ike ", "Jo ", "Kit ", "Lou ", "May ", "Ned ", "Ola ", "Ray "}; return v; }
inline const std::array<std::string, 16>& wordy() { static const std::array<std::string, 16> v{"", "Big ", "Blue ", "Golden ", "Green ", "Happy ", "Little ", "Lost ", "Lucky ", "Merry ", "Quiet ", "Red ", "Sunny ", "Tiny ", "Twin ", "Wild "}; return v; }
/** the n-th name of these patterns, going through the patterns first; empty past the end */
inline std::string nth(const List& ps, const List& who, const List& at, size_t n, int spot = 0, const std::string& kin = "", const std::string& lane = "") {
  if (who.empty() && at.empty()) return ""; size_t longest = std::max(who.size(), at.size());
  std::vector<const std::string*> use; for (const auto& p : ps) if (!(p.find('%') != std::string::npos ? who : at).empty()) use.push_back(&p); if (use.empty()) return "";
  const size_t p = n % use.size(), k = n / use.size(); if (k >= longest) return ""; const List& l = use[p]->find('%') != std::string::npos ? who : at; if (k >= l.size()) return "";
  const size_t i = (k + p * 7) % l.size(); return put(*use[p], (&l == &who ? given() : wordy())[(size_t)spot] + l[i] + (&l == &who ? kin : lane), l[(i + 31) % l.size()] == l[i] ? l[(i + 1) % l.size()] : l[(i + 31) % l.size()]);
}
inline int cellOf(double x, double z, double cell, int k, int step, const std::string& trade) {   // (each trade counts from another number: neighbours of different trades are not all of one family)
  uint32_t h = 2166136261u; for (unsigned char c : trade) h = (h ^ c) * 16777619u;
    // the number of the cell, neighbours far from one another
  const auto m = [k](long v) { return (int)(((v % k) + k) % k); }; return (int)(((long)(m((long)std::floor(x / cell)) + k * m((long)std::floor(z / cell))) * step + (long)(h % 9973)) % (k * k)); }
/** which of the n x n squares of its cell a place is in */
inline int spotOf(double x, double z, double cell, int n) { const auto f = [&](double v) { return std::min(n - 1, (int)((v / cell - std::floor(v / cell)) * n)); }; return f(x) + n * f(z); }
/** a narrow front (under 5 m) may have a neighbour in its own 3.5 m square: which quarter of the square, 1 to 4; 0 for a wide one */
inline int quarterOf(double x, double z, double wide) { return wide >= 5 ? 0 : 1 + spotOf(x, z, CELL / 4, 2); }
inline const std::array<std::string, 16>& barrio() { static const std::array<std::string, 16> v{"", " Nº 2", " del Barrio", " Feliz", " Express", " Real", " Central", " del Sol", " del Norte", " del Sur", " Imperial", " Ideal", " del Valle", " Popular", " del Mar", " Universal"}; return v; }
inline double metresX(double lon) { return (lon + 122.412) * 111320 * 0.79024; }   // the whole city on one plane, whatever the tile's own origin
inline double metresZ(double lat) { return -(lat - 37.793) * 110990; }
inline std::string hoodOf(double lat, double lon) { for (const Hood& h : hoods()) if (std::hypot(metresX(lon) - metresX(h.lon), metresZ(lat) - metresZ(h.lat)) < h.r) return h.key; return ""; }

/** the names the city really has (christen fills it, before any tile is built): a made-up one that meets one of them is changed */
inline std::set<std::string>& real() { static std::set<std::string> s; return s; }
inline std::string own(const std::string& s) { return real().count(s) ? s + " & Co." : s; }

inline Name nameAt(double lat, double lon, const std::string& trade, const std::string& label, bool wit = true, double wide = 9) {
  const Trade* T = tradeOf(trade, label); if (!T) return {label, ""}; const std::string hood = hoodOf(lat, lon); const double x = metresX(lon), z = metresZ(lat); const std::string& key = T->patterns[0]; const int spot = spotOf(x, z, CELL, 4), quarter = quarterOf(x, z, wide);
  static const std::array<const char*, 5> KIN{"", "-Ross", "-Ruiz", "-Lee", "-Webb"}, LANE{"", " Hill", " Lane", " Bay", " Row"};   // narrow fronts only
  if (hood == "chinatown") {
    static const std::vector<std::array<const char*, 2>> A{{"永", "Wing"}, {"新", "Sun"}, {"金", "Kam"}, {"福", "Fook"}, {"和", "Wo"}, {"龍", "Lung"}, {"祥", "Cheung"}, {"美", "Mei"}, {"東", "Tung"}, {"大", "Tai"}, {"中", "Chung"}, {"南", "Nam"}, {"德", "Tak"}, {"生", "Sang"}, {"華", "Wah"}},
      B{{"興", "Hing"}, {"利", "Lee"}, {"記", "Kee"}, {"發", "Fat"}, {"豐", "Fung"}, {"源", "Yuen"}, {"華", "Wah"}, {"生", "Sang"}, {"祥", "Cheung"}};
    static const List how{"% #", "% # Co.", "New % #", "Lucky % #", "% & Sons #", "Old % #"};
    static const std::vector<std::array<std::string, 2>> two = [] { std::vector<std::array<std::string, 2>> v; for (const auto& a : A) for (const auto& b : B) if (std::string(a[0]) != b[0]) v.push_back({std::string(a[0]) + b[0], std::string(a[1]) + " " + b[1]}); return v; }();
    const size_t n = (size_t)cellOf(x, z, ZH_CELL, ZH_K, 131, key), h = n % how.size(); const auto& q = two[(n / how.size() + h * 23) % two.size()];
    std::string s = how[h]; s.replace(s.find('%'), 1, q[1]); s.replace(s.find('#'), 1, T->noun); 
    // the third character of the house, by the spot in the cell (only characters the sign sheet has)
    static const std::vector<std::array<const char*, 2>> C{{"", ""}, {"興", "Hing"}, {"利", "Lee"}, {"記", "Kee"}, {"發", "Fat"}, {"豐", "Fung"}, {"源", "Yuen"}, {"華", "Wah"}, {"生", "Sang"}, {"祥", "Cheung"}, {"永", "Wing"}, {"新", "Sun"}, {"金", "Kam"}, {"福", "Fook"}, {"和", "Wo"}, {"龍", "Lung"}, {"美", "Mei"}, {"東", "Tung"}, {"大", "Tai"}, {"中", "Chung"}, {"南", "Nam"}, {"德", "Tak"}};
    const size_t k = (size_t)spotOf(x, z, ZH_CELL, 5); if (k >= C.size()) return {own(s + " No. " + std::to_string(k - C.size() + 2)), q[0] + T->han};
    if (k) s.insert(s.find(q[1]) + q[1].size(), std::string(" ") + C[k][1]); return {own(s), q[0] + C[k][0] + T->han};
  }
  if (wit && spotOf(x, z, WIT_CELL, 5) == 12) { const size_t n = (size_t)cellOf(x, z, WIT_CELL, WIT_K, 119, key) * 2 + 1; if (n < T->wits.size()) return {T->wits[n], ""}; }   // (the odd ones; christen has the even)
  const int c = cellOf(x, z, CELL, K, 211, key); size_t n = (size_t)c;
  if (!hood.empty()) {
    const List &who = hoodPeople(hood), &at = hoodLocal(hood); List ps = T->patterns;
    if (hood == "mission") { const std::string w = T->es; ps = {w + " %", w + " @", "%'s " + w, w + " & Más %", w + " Nueva @", w + " Donde %", "@ " + w, w + " de %", w + " y Algo Más @", "Casa %", w + " Económica @", w + " Familiar %"}; if (w == "Café") ps[9] = "Café Casa %"; }
    const bool es = hood == "mission"; std::string s = nth(ps, es || spot == 0 ? who : List{}, at, n, es ? 0 : spot, es ? "" : KIN[quarter], es ? "" : LANE[quarter]); if (es && !s.empty()) s += barrio()[(size_t)spot] + (quarter ? std::string(" ") + "ABCD"[quarter - 1] : ""); if (hood == "mission" && !s.empty() && s.compare(0, 5, "Casa ") == 0) s += " · " + std::string(T->es); if (!s.empty()) return {own(s), ""};
  }
  const std::string s = nth(T->patterns, people(), local(), n, spot, KIN[quarter], LANE[quarter]); if (!s.empty()) return {own(s), ""};
  const List& w = people(); return {own(given()[(size_t)spot] + w[n % w.size()] + " & " + w[(n * 7 + 3) % w.size()] + KIN[quarter] + " " + T->noun), ""};   // (past the end of the list)
}
/** Paris: the front nobody knows, by the same grid: its trade with a family's name or a place's */
inline std::string parisAt(double lat, double lon, const std::string& label, double wide = 9) {
  static const List ps{"L %", "L Maison %", "L Chez %", "L % & Fils", "L % et Cie", "L % Sœurs", "% L", "L Au Petit %", "L Atelier %", "L % Père"};
  static const List who{"Aubry","Auger","Bailly","Barbier","Baron","Barre","Benoît","Berger","Bertin","Besson","Blanchet","Bodin","Bonnet","Boucher","Boulanger","Bourdon","Bouvier","Breton","Briand","Brunet","Camus","Carlier","Caron","Carpentier","Chabot","Charpentier","Chauvin","Chevalier","Clément","Colin","Collet","Cordier","Coste","Cousin","Daniel","David","Delaunay","Delmas","Denis","Descamps","Devaux","Diallo","Dumas","Dumont","Dupuis","Durand","Duval","Étienne","Fabre","Faure","Fernandez","Ferrand","Fleury","Fontaine","Fournier","Gaillard","Garnier","Gauthier","Gautier","Gilbert","Girard","Giraud","Godard","Gros","Guérin","Guichard","Guillot","Hamel","Hamon","Hardy","Hébert","Henry","Hubert","Huet","Humbert","Imbert","Jacob","Jacquet","Joly","Jourdan","Julien","Klein","Lacroix","Lambert","Langlois","Laurent","Lebon","Leclerc","Lefort","Legrand","Lejeune","Lemaire","Lenoir","Leroux","Lévêque","Louis","Maillard","Mallet","Marchal","Marchand","Marty","Masson","Mathieu","Menard","Mercier","Meunier","Meyer","Michel","Millet","Monnier","Moreau","Morel","Morin","Moulin","Nguyen","Nicolas","Noël","Olivier","Pasquier","Paul","Pelletier","Perret","Perrin","Picard","Poirier","Poulain","Prévost","Renard","Renaud","Rey","Richard","Rivière","Robin","Roche","Rolland","Roussel","Roy","Royer","Sanchez","Schmitt","Simon","Tessier","Thibault","Vasseur","Vidal","Weber"};
  static const std::array<const char*, 5> KIN{"", "-Roy", "-Blanc", "-Petit", "-Leroy"};   // narrow fronts only
  static const std::array<std::string, 16> first{"", "Ada ", "Anne ", "Cléo ", "Ève ", "Guy ", "Jean ", "Léa ", "Léon ", "Lou ", "Luc ", "Max ", "Nina ", "Paul ", "Rose ", "Zoé "};
  const double x = (lon - 2.35) * 111320 * 0.6579, z = -(lat - 48.86) * 111200; const size_t n = (size_t)cellOf(x, z, CELL, K, 211, label); std::string s = ps[n % ps.size()];   // (K * K = 1369 numbers, 10 x 146 names)
  if (const size_t a = s.find('L'); a != std::string::npos) s.replace(a, 1, label);
  s.replace(s.find('%'), 1, first[(size_t)spotOf(x, z, CELL, 4)] + who[(n / ps.size() + n % ps.size() * 37) % who.size()] + KIN[(size_t)quarterOf(x, z, wide)]); return s;
}
/** made-up names already hung on listed places (christen), in the index's own metres: a tile's names keep away from them */
inline std::map<std::string, std::vector<std::array<double, 2>>>& hung() { static std::map<std::string, std::vector<std::array<double, 2>>> m; return m; }
/** Paris has nothing to christen, but its real names must be known all the same: before any tile is built */
inline void know(const pois::Index& ix) { for (const auto& t : ix.tiles) for (const auto& p : t.second) if (p.source != 8 && !p.name.empty()) real().insert(p.name); }
struct Pool { List puns, things, tails; };
inline const Pool& poolOf(bool french, const std::string& key) {
  static const std::array<std::map<std::string, Pool>, 2> all = [] { std::array<std::map<std::string, Pool>, 2> m; using shop_names_wit::split;
    for (int fr = 0; fr < 2; fr++) { std::set<std::string> seen; const auto add = [&](Pool& q, const List& v) { for (const auto& s : v) if (seen.insert(s).second) q.puns.push_back(s); };   // (a name in two trades' lists would come twice in one street)
      if (!fr) for (const auto& [k, t] : trades()) { Pool& q = m[0][k]; add(q, t.wits); }
      for (const auto& [k, s] : fr ? shop_names_wit::paris() : shop_names_wit::sf()) { Pool& q = m[(size_t)fr][k]; add(q, split(s.puns)); q.things = split(s.things); q.tails = split(fr ? shop_names_wit::parisTails() : shop_names_wit::sfTails()); } }
    return m; }();
  static const Pool none; const auto i = all[french].find(key); return i == all[french].end() ? none : i->second;
}
/** the patterns with something of the city in them, for a quarter (the Mission's in Spanish) */
inline List localPatterns(const Trade& T, const std::string& hood) { if (hood == "mission") { const std::string w = T.es; return {w + " @", w + " Nueva @", "@ " + w, w + " y Algo Más @", w + " Económica @"}; } List v; for (const auto& p : T.patterns) if (p.find('@') != std::string::npos) v.push_back(p); return v; }
/** The names of one tile's fronts: a witty one first, then a thing with a tail ("Le Peigne de Minuit") or something of the quarter, and only when these run out a family's name (nameAt, parisAt).
 *  Every list is dealt out to 4 x 4 tiles, over and over: the same share is 600 m away at the least, so a tile needs to know only its own fronts, and the order the tiles load in does not matter. */
struct Namer {
  static constexpr int M = 4; size_t share = 0; uint32_t salt = 0; bool french = false; std::set<std::string> here;
  Namer(bool fr, long tx, long tz) : french(fr) { const auto m = [](long v) { return (size_t)(((v % M) + M) % M); }; share = m(tx) + M * m(tz); salt = (uint32_t)(tx * 73856093) ^ (uint32_t)(tz * 19349663); salt ^= salt >> 13; }
  static uint32_t hash(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }
  static size_t letters(const std::string& s) { size_t n = 0; for (unsigned char c : s) n += (c & 0xc0) != 0x80; return n; }
  bool free(const std::string& s, double x, double z) const { if (here.count(s) || real().count(s)) return false; const auto i = hung().find(s); if (i != hung().end()) for (const auto& q : i->second) if (std::hypot(q[0] - x, q[1] - z) < APART * 1.04) return false; return true; }
  /** this tile's share of N names, the short ones only at first */
  template <class F> std::string deal(size_t N, uint32_t h, double x, double z, size_t fit, const F& name) const {
    const size_t off = (share + h) % (M * M); if (N <= off) return ""; const size_t n = (N - 1 - off) / (M * M) + 1; std::string longer;
    for (size_t i = 0; i < n; i++) { const std::string s = name(off + M * M * ((i + salt) % n)); if (!free(s, x, z)) continue; if (letters(s) <= fit) return s; if (longer.empty() || letters(s) < letters(longer)) longer = s; }
    return longer;
  }
  static std::string pair(const List& a, const List& b, size_t j) { const size_t N = a.size() * b.size(), k = j * (N % 7919 ? 7919 : 7907) % N, p = k % a.size(); return a[p] + '\n' + b[(k / a.size() + p * 7) % b.size()]; }   // (each pair once)
  Name at(double lat, double lon, double x, double z, const std::string& trade, const std::string& label, double wide) {
    const std::string hood = french ? "" : hoodOf(lat, lon); const Trade* T = french ? nullptr : tradeOf(trade, label); if (!french && !T) return {label, ""}; if (hood == "chinatown") return nameAt(lat, lon, trade, label, false, wide);
    std::string key = label; if (T) for (const auto& [k, t] : trades()) if (&t == T) key = k; const Pool& P = poolOf(french, key); const uint32_t h = hash(key); const size_t fit = (size_t)std::min(30.0, std::max(14.0, wide * 3.6)); std::string s;
    const auto pun = [&] { return deal(P.puns.size(), h, x, z, fit, [&](size_t j) { return P.puns[j]; }); };
    const auto thing = [&]() -> std::string { static const List tails = shop_names_wit::split(shop_names_wit::parisTails()); const List own1{label}; const List &a = P.things.empty() ? own1 : P.things, &b = P.tails.empty() ? tails : P.tails; if (!french && P.things.empty()) return "";
      return deal(a.size() * b.size(), h, x, z, fit, [&](size_t j) { std::string q = pair(a, b, j); q[q.find('\n')] = ' '; return q; }); };
    const auto quarter = [&](const std::string& hd) -> std::string { if (french) return ""; const List ps = localPatterns(*T, hd); const List& w = hd.empty() ? local() : hoodLocal(hd); if (w.empty()) return "";
      return deal(ps.size() * w.size(), h, x, z, fit, [&](size_t j) { const std::string q = pair(ps, w, j); const size_t c = q.find('\n'); return put(q.substr(0, c), q.substr(c + 1), ""); }); };
    const uint32_t c = hash(std::to_string(std::lround(x * 2)) + "," + std::to_string(std::lround(z * 2))) >> 7;
    if (!hood.empty() && c % 2) s = quarter(hood); else if (hood.empty() && !french && c % 5 == 0) s = quarter("");
    if (s.empty()) s = pun(); if (s.empty() && !hood.empty()) s = quarter(hood); if (s.empty()) s = thing(); if (s.empty()) s = quarter("");
    if (!s.empty()) { here.insert(s); return {s, ""}; }
    return french ? Name{parisAt(lat, lon, label, wide), ""} : nameAt(lat, lon, trade, label, false, wide);
  }
};
/** for the count: 'w' as written, 't' a thing with a tail, 'l' of the quarter or the city, 'f' a family's */
inline char kindOfName(bool french, const std::string& s) {
  static const std::array<std::map<std::string, char>, 2> all = [] { std::array<std::map<std::string, char>, 2> m; for (int fr = 0; fr < 2; fr++) { const auto tails = shop_names_wit::split(fr ? shop_names_wit::parisTails() : shop_names_wit::sfTails());
      List keys; for (const auto& t : fr ? shop_names_wit::paris() : shop_names_wit::sf()) keys.push_back(t.first); if (!fr) for (const auto& t : trades()) keys.push_back(t.first);
      for (const auto& k : keys) { const Pool& P = poolOf(fr, k); for (const auto& a : P.puns) m[(size_t)fr].emplace(a, 'w'); for (const auto& a : P.things) for (const auto& b : tails) m[(size_t)fr].emplace(a + " " + b, 't'); }
      if (!fr) for (const auto& [k, t] : trades()) { List hs{""}; for (const Hood& h : hoods()) hs.push_back(h.key); for (const auto& h : hs) for (const auto& p : localPatterns(t, h)) for (const auto& w : h.empty() ? local() : hoodLocal(h)) m[0].emplace(put(p, w, ""), 'l'); } }
    return m; }();
  if (const auto i = all[french].find(s); i != all[french].end()) return i->second; if (french) for (const auto& b : shop_names_wit::split(shop_names_wit::parisTails())) if (s.size() > b.size() + 1 && s.compare(s.size() - b.size() - 1, b.size() + 1, " " + b) == 0) return 't'; return 'f';
}
/** has this name nothing but the trade in it? */
inline bool bare(const std::string& name) {
  static const std::set<std::string> more{"dry cleaners", "barbershop", "barber", "laundromat", "real estate", "liquor", "nail salon", "beauty salon", "salon", "coffee shop", "deli", "florist", "grocery", "bar", "hardware store", "donuts", "tailor", "spa", "massage", "optometry", "jewelry", "furniture", "clothing", "dentist", "store", "shop", "smoke shop", "corner store"};
  static const std::set<std::string> all = [] { std::set<std::string> s = more; for (const auto& t : trades()) { std::string l; for (char c : t.first) l += (char)std::tolower((unsigned char)c); s.insert(l); } return s; }();
  std::string l; for (char c : name) l += (char)std::tolower((unsigned char)c); return all.count(l) > 0;
}
/** the places on the list that have only their trade for a name get one; returns how many. Real names within reach are never repeated. */
inline int christen(pois::Index& ix) {
  std::vector<pois::Poi*> v; std::map<std::string, std::vector<const pois::Poi*>> on; int did = 0;
  for (auto& t : ix.tiles) for (pois::Poi& p : t.second) { if (p.trade != "closed" && (p.source == 8 || bare(p.name)) && tradeOf(p.trade, p.name)) v.push_back(&p); else { on[p.name].push_back(&p); real().insert(p.name); } }
  const auto free = [&](const std::string& s, const pois::Poi* p) { const auto i = on.find(s); if (i != on.end()) for (const auto* q : i->second) if (std::hypot(q->x - p->x, q->z - p->z) < APART * 1.04) return false; return true; };
  for (pois::Poi* p : v) {
    const double lat = ix.originLat + p->z / 110990, lon = ix.originLon + p->x / (111320 * std::cos(ix.originLat * 0.017453292519943295)); const Trade* T = tradeOf(p->trade, p->name); Name n; const std::string hood = hoodOf(lat, lon);
    if (hood != "chinatown" && hood != "mission") for (size_t k = 0, from = (size_t)std::abs(std::lround(p->x * 3 + p->z * 7)), many = T->wits.size(); k < many && n.text.empty(); k++) if (const std::string& s = T->wits[(from + k) % many]; free(s, p)) n.text = s;
    if (n.text.empty()) n = nameAt(lat, lon, p->trade, p->name, false);
    if (const std::string first = n.text; !free(first, p)) for (int k = 2; k < 9 && !free(n.text = first + " No. " + std::to_string(k), p); k++) {}
    p->sign = n.text; p->han = n.han; on[n.text].push_back(p); hung()[n.text].push_back({p->x, p->z}); did++;
  }
  for (auto& t : ix.tiles) std::stable_sort(t.second.begin(), t.second.end(), pois::Index::less);   // (two of one name on one spot now differ)
  return did;
}
}  // namespace shop_names_sf
}  // namespace geo
