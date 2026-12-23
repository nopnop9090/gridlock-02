// GRIDLOCK '02 - what people say
#include "people/lines.h"

#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};

// ---- what people say --------------------------------------------------------
// the player on wheels
SAY(L_NEAR, "Watch it!", "Yo!", "Hey, I'm walkin' here!", "Whoa!", "Slow down!", "Sidewalk's for walkin'!", "You crazy?!", "Easy, hotshot!",
    "Where's the fire, kid?", "My knees can't take this.", "You got brakes on that thing?", "Learn to steer!", "I almost dropped my knish!", "Nice. Real nice.",
    "Your mother know you do this?")

SAY(L_BUMP, "Ow! What the--", "Are you KIDDING me?", "My coffee!", "Unbelievable!", "I'm calling the cops!", "Every. Single. Day.", "That was my good hip!",
    "You're paying for this suit!", "I just had this cleaned!", "Only in New York.", "I'll sue! My cousin's a lawyer!", "What am I, a speed bump?")

SAY(L_GASP, "Ohhh!", "Ooh, that hurt.", "You good?", "He's okay!", "Oof!", "Walk it off!", "Shake it off, kid!", "I felt that from here.",
    "That's gonna leave a mark.", "Put some ice on it!", "Somebody get him a bagel.", "And THAT is why I take the bus.")

SAY(L_CHEER, "YOOO!", "Did you see that?!", "That was crazy!", "Aw, sick!", "Get it!", "Do it again!", "Off the hook!", "Somebody film this kid!",
    "How is that even possible?", "Ten outta ten!", "My man!", "That's what I'm talkin' about!", "Bananas! Absolutely bananas!", "Kid's got rubber bones!",
    "Ma, you gotta see this!", "I'd pay to see that!", "Physics just quit!")

SAY(L_STUNT, "Did that thing just FLY?!", "He jumped it! He JUMPED it!", "Is this a movie?", "Where's the camera crew?", "Whoa-ho-ho!",
    "I gotta get my eyes checked.", "They do that every day here?", "Who gave him a license?!", "That's comin' outta the deposit!", "Look, up in the sky!")

SAY(L_WATCH, "This kid's pretty good.", "I used to skate. Then I got knees.", "Show us something!", "Do a kickflip!", "Is this gonna be on TV?",
    "My nephew does that. Not that good.", "Go big or go home!", "Keep it movin', kid!", "Five bucks says he falls.", "Ten says he doesn't.")

// cars and crashes
SAY(L_DODGE, "WHOA!", "Are you out of your MIND?!", "It's a SIDEWALK!", "Watch where you're goin'!", "Hey! HEY!", "You drive like my mother-in-law!",
    "The road's over THERE!", "Sweet mercy!", "Who taught you to drive?!", "I got a family!", "That's it, I'm movin' to Jersey!", "You nearly took my hat off!")

SAY(L_HORN, "Yeah, yeah, I hear ya!", "Honk at THIS!", "Lean on it, why don't ya!", "Hold your horses!", "I'm walkin' here!", "What, you got a baby in there?",
    "Go around!", "Relax, pal!")

SAY(L_CRASH, "Ooh, that's gonna cost him.", "Somebody call 911!", "Everybody okay?", "Did you see that?!", "And that's why I take the subway.",
    "There goes his insurance.", "That'll buff right out.", "He came outta nowhere!", "I saw the whole thing!", "Is that a hubcap?",
    "Alternate side parking, huh?", "Wait'll the wife hears about this.", "That was a nice car, too.")

SAY(L_LOOK, "What happened here?", "Give 'em some room, people!", "Anybody a doctor?", "I'm getting a picture of this.",
    "Nothin' to see here. Move over, I can't see.", "Oh, this is gonna be on the news.", "Is he breathing? He's breathing.", "Somebody get the guy some water!")

SAY(L_ROAD, "Come on, come on...", "Longest light in the city.", "Walk. Don't walk. Make up your mind.", "I could've been there by now.",
    "After you. No, after you.", "This light hates me.", "Is this thing even working?")

// guns, fists and trouble
SAY(L_GUN, "GUN!", "RUN!", "He's got a gun!", "Get down! GET DOWN!", "Oh no, oh no, oh no--", "Somebody call the cops!", "Not today! NOT TODAY!",
    "Get inside! Go!", "Move! Move! Move!", "I am NOT dying on a Tuesday!")

SAY(L_BOOM, "WHAT WAS THAT?!", "It's gonna blow!", "Everybody back!", "RUN! RUN!", "Holy smokes!", "My ears!", "Get away from the car!")

SAY(L_FIGHT, "Fight! Fight!", "Hey, break it up!", "Hit him with the left!", "Fuhgeddaboudit!", "I got five on the little guy!", "Take it to the Garden!",
    "Somebody do something! Not me.", "Ooooh, he felt that!", "Leave him alone!", "What is this, a hockey game?")

SAY(L_ANGRY, "You wanna go? Let's GO!", "Big mistake, pal!", "Oh, now you done it!", "You picked the wrong guy!", "I boxed Golden Gloves, ya bum!",
    "C'mere! C'MERE!", "Nobody touches the hat!", "That all you got?!", "I grew up on Flatbush Avenue!", "Put 'em up!")

SAY(L_HURT, "Ow! What's your problem?!", "Oh, COME on!", "Why?!", "What'd I ever do to you?", "Somebody help!", "Take the wallet! Take it!",
    "You're nuts! NUTS!", "Leave me alone!", "I have a dentist appointment!", "Not the face!")

SAY(L_RISE, "Ooh, my back...", "Did anybody get the plate?", "I'm alright. I'm alright.", "What hit me?", "I'm gonna feel that tomorrow.", "Where's my shoe?",
    "I need to sit down.", "That's it. I'm movin' to Florida.", "Is this heaven? No... it's Midtown.", "Ow. Ow. Ow. Ow.")

SAY(L_JACKED, "HEY! THAT'S MY CAR!", "Get outta my car!", "Stop! THIEF!", "I still got payments on that!", "My sandwich is in there!",
    "You won't get far, it's outta gas!", "That's my BROTHER'S car!", "Bring that back! BRING IT BACK!", "I just had it washed!")

SAY(L_JACKBIKE, "HEY! THAT'S MY BIKE!", "Get offa my bike!", "Stop! THIEF!", "My lunch is on that!", "I only just got that!",
    "It pulls to the left! Serves you right!", "That's my BROTHER'S bike!", "Bring that back! BRING IT BACK!", "I locked it! I ALWAYS lock it!")

SAY(L_JACKBUS, "HEY! That's a city BUS!", "There's people on there!", "You need exact change, pal!", "You can't steal the CROSSTOWN!", "Fine! YOU drive it!",
    "I got a schedule to keep!", "Bring that back! BRING IT BACK!")

SAY(L_JACKTRUCK, "HEY! THAT'S MY TRUCK!", "I got deliveries in there!", "The boss is gonna KILL me!", "Stop! THIEF!", "There's a piano in there!",
    "Bring that back! BRING IT BACK!")

SAY(L_JACKCOP, "That's a POLICE car, genius!", "You are in SO much trouble!", "Officer needs assistance! And a ride!",
    "Bring back that car! My lunch is in it!", "Stop! That's city property!")

SAY(L_YANK, "Outta the car! OUT!", "Gimme my car back!", "Got ya, ya punk!", "This is MY seat!")

SAY(L_COPS, "Hello, 911? You're not gonna believe this.", "Yeah, police? Send everybody.", "Officer! OFFICER!", "Yes, I'll hold. I'll HOLD?!",
    "I need the cops, corner of right here!", "He's wearing... clothes. Regular clothes!", "Yes ma'am, I can describe him.",
    "They're putting me on hold again!")

SAY(L_AIMED, "Okay! Okay! Easy!", "Take it, take whatever you want!", "I got forty bucks and a MetroCard!",
    "Don't shoot! I'm a baseball fan, I've suffered enough!", "Be cool, man. Be cool.", "Hands are up! See? Up!")

SAY(L_FLEE, "AAAH!", "Help!", "Outta my way!", "Go, go, go!", "Taxi! TAXI!", "He's nuts!", "I'm too young! I'm fifty-three!", "Somebody stop him!", "Mommyyy!")

// daily life
SAY(L_PHONE, "I'm on the corner. No, the OTHER corner.", "Can you hear me now? ...Now?", "Buy low! Low! LOW!", "You're breaking up. No, the phone!",
    "I'm five minutes away. (I'm not.)", "Tell him I'm in a meeting.", "Ma. Ma. MA. I ate.", "So I says to him, I says...",
    "What do you mean the deal fell through?", "I got nights and weekends free!", "Who is this? No, who is THIS?", "Yeah, I'm in the city. It's loud.",
    "He sent it by fax. By FAX!", "No, you hang up.", "I paid three hundred for this phone.")

SAY(L_CHAT, "So he says to me, he says...", "Get outta here!", "No! He did NOT.", "Two bedrooms, eighteen hundred. Can you believe it?",
    "I'm tellin' ya, best slice in the city.", "You gotta see this show.", "She moved to HOBOKEN.", "That's what I said!",
    "It's not the heat, it's the humidity.", "Next year's their year. I can feel it.", "Rent-controlled! Since 1974!",
    "And then the pigeon took the WHOLE sandwich.", "I don't cook. I have menus.", "The seven train? Don't get me started.", "You call that a bagel?",
    "He's an actor. So, a waiter.")

SAY(L_TOURIST, "Excuse me, is this the Empire State?", "Everything is so TALL!", "Honey, get the billboard in!", "Which way is Times Square?",
    "Are we in Brooklyn?", "Say cheese!", "It smells... historic.", "Is that a real cowboy?", "The guidebook said nothing about this.",
    "Eleven dollars for a SANDWICH?", "Do we tip him?", "I think that man is famous.", "Look! Steam! From the street!", "One more picture. Just one more.")

SAY(L_BIZ, "Outta the way, I'm late.", "Move it, people!", "Sell. SELL!", "I need it yesterday.", "Lunch is for interns.", "Synergy. Remember that word.",
    "I bill by the minute, pal.", "The market's down again...")

SAY(L_WALK, "Smells like pretzels.", "Pigeons. Rats with wings.", "Where'd I park?", "Love this town.", "Eight million people and I step in gum.",
    "Is that a cloud? I don't trust it.", "Coffee first. Then the world.", "They're digging up the street AGAIN?", "I walked thirty blocks today. Thirty!",
    "Every shoe store has a going-out-of-business sale. For ten years.", "Best city in the world. Worst parking.", "Home team lost again.")

SAY(L_VEND, "Hot dogs! Get 'em while they're hot!", "Mustard, onions, the works!", "Pretzels here! Pretzels!", "Three dollars, my friend!",
    "Cold soda! Ice cold!", "Hey boss, you hungry?", "Best dog in the city! Ask anybody!", "Who's next? You? You!", "No sauerkraut? Who raised you?")

SAY(L_BUY, "One with everything.", "Extra mustard, chief.", "That's a hot dog.", "Three dollars? It was one-fifty!", "Mmm. Worth it.",
    "Hold the onions, I got a date.", "Keep the change.")

SAY(L_HAIL, "TAXI!", "Yo, taxi!", "Hey! Over here!", "He was empty! He was EMPTY!", "Midtown! I'm going to Midtown!", "Come on, light's on!",
    "Fifteen minutes. Fifteen!")

SAY(L_PAPER, "Huh. Page Six is all lies.", "They blew it in the ninth.", "Says here it might rain.", "Seven letters... 'nuisance'...", "Rents are up. Shocker.",
    "Horoscope says stay home.")

SAY(L_PIC, "Say cheese!", "Smile! You're in New York!", "A little to the left!", "This is going in the album.", "Did you blink? You blinked.",
    "Twenty-four exposures, make it count.")

SAY(L_JOG, "On your left!", "Pace... is... good...", "Six more miles!", "Coming through!", "Why do I do this?")

SAY(L_DOG, "Good boy!", "He doesn't bite. Much.", "Come on, do your business.", "Leave the pigeon alone, Rocky.", "Heel! HEEL! ...Close enough.",
    "He's a rescue. So am I.")

SAY(L_RAIN, "Five bucks for this umbrella. Five!", "There goes my hair.", "Told ya it was gonna rain.", "Every cab's taken. Of course.",
    "I just HAD these shoes shined!", "Nice weather for ducks.")

SAY(L_NIGHT, "City that never sleeps. I'm tryin' to.", "You know a place that's open?", "One more, then home.", "I love this town at night.",
    "Which way's the after-party?", "Hold the last train!")

SAY(L_PARK, "You forget you're in the city.", "Smell that? Trees!", "Watch out for the horses.", "Leaves are turning.", "I'd live here if they let me.",
    "Did that squirrel just wink at me?")

SAY(L_BRIDGE, "Don't look down.", "What a view, huh?", "Halfway! I think.", "You can see Jersey from here. Sorry.", "It's windy up here!",
    "Get the skyline behind us!")

SAY(L_JERSEY, "We got parking here, y'know.", "That's the best view of the city. From HERE.", "City people...", "Right on red, buddy!",
    "Tomatoes are comin' in nice.", "Nobody pumps their own gas.", "Turnpike's a mess.")

SAY(L_DANCE, "Drop it!", "That's my JOINT!", "Turn it up!", "Ayyyy!", "Uh! Uh!", "Rock with it!", "Who brought the tape? RESPECT.")

SAY(L_STARE, "Can I help you?", "You want somethin'?", "Do I know you?", "What are you lookin' at?", "Personal space, pal.", "Nice shoes.",
    "I don't have any change.")

SAY(L_THANKS, "Thanks, bub.", "Watch your step.", "'Scuse me.", "Pardon.", "Comin' through.")
SAY(L_SPLASH, "He went IN!", "In the HUDSON?! Oh, buddy, no.", "Man overboard!", "You're gonna need shots for that.", "Hope he can swim!")
#undef SAY
