#pragma once
#include <array>
namespace copperwild::content
{
inline constexpr std::array<const char*,30> itemLore {{
    "A little branch stiffened around a broken copper trace; a living bud still clings to its tip",
    "A patched cape with living moss along its hem; soft enough to sleep under, warm beside old contacts",
    "A root has grown through a hole where a signal once passed",
    "Its tip still finds warmth under the coldest floor",
    "Used to carry a loose thread across an unreachable gap",
    "Gives no flame; becomes brighter beside a patient current",
    "Keeps ceramic rain out of the seams",
    "A light winding sewn inside a traveller's shoulders",
    "Dust falls off it in patterns that resemble old roads",
    "Too regular to be a seed, too alive to be a gear",
    "Holds the shape of a sound after its loudness has gone",
    "Shows a path through the moss when held at an angle",
    "Pulls a fine thread through cracked insulation",
    "Carries the last warmth of a contact to a colder place",
    "Its two prongs never quite agree, which makes it useful",
    "Measures distance by the echoes beneath a floor",
    "A reed wick wrapped around a scrap of copper",
    "Joins two routes while leaving their old scars visible",
    "The inside smells of gardens that no longer have daylight",
    "Its lining follows the old roads in several directions",
    "Light enough to hear rain before it reaches the ground",
    "Cut from cloth once placed between things that must not touch",
    "Collected from the curtains of an abandoned workshop",
    "Every repair makes a small map of a previous expedition",
    "Misses one pulse in a pattern nobody has counted to the end",
    "Something living has learned which way the warmth travels",
    "Permission to pass, impressed into metal without a language",
    "There is no obvious beginning, but there are several ways through",
    "A reed that only answers after the traveller stops listening for it",
    "Makes two adjacent traces appear to have different lengths",
}};
inline constexpr std::array<const char*,30> itemUses {{
    "Clear a careful opening in roots.",
    "Settle among living growth.",
    "Follow a living route.",
    "Trace warmth beneath a contact.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Remain beneath the Ceramic Rain.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Preserve and compare a response.",
    "Look beneath established growth.",
    "Stitch a crossing or bind loose insulation.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Enter a charged passage.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Let a winding recognise an earlier kindness.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
    "Its particular story use is still being discovered.",
}};
inline constexpr std::array<const char*,3> disciplineTitles {{"THE BROKEN CONNECTIONS","THE REMAINING WARMTH","THE THINGS THAT ANSWER"}};
inline constexpr std::array<const char*,3> disciplineText {{
"You begin noticing interrupted traces and learning to mend them. This might lead through Silt Between the Pins into the Underbus Gardens.",
"You learn which structures still carry a current and where that warmth goes. This could uncover the Warm Contact and eventually the Ceramic Rain.",
"You distinguish echoes from responses. Familiar ruins reveal old messages, leading towards the Memory Orchard and the Unlit Return."
 }};
inline constexpr std::array<const char*,4> engineTitles {{"THE LIVING CIRCUIT","THE MEMORY OF METAL","THE INTERTWINED CURRENTS","THE BORROWED PRESENCE"}};
inline constexpr std::array<const char*,4> engineNames {{"SYNTH","METALLIC","FREQUENCY MODULATION","HOST"}};
inline constexpr std::array<const char*,4> engineText {{
"You learn to guide the synthesized overgrowth, coaxing roots along broken traces and tending shoots around old contacts. Living paths begin to open where the circuitry has fallen apart.",
"You learn how old metal holds a vibration. Sleeping plates, hollow towers and weathered coils begin to reveal which parts of the machine still belong together.",
"You learn how one current changes the shape of another. Following their crossings, you find paths through structures that seem still until something answers beside them.",
"Beyond the familiar engines, another presence answers. You lend it a place in your circuitry and learn to keep hold of the returning thread. Its borrowed voice can reach where yours cannot. Each invitation carries a risk: something may begin listening from the other side."
 }};
inline constexpr const char* intro=R"(Copper roads disappear beneath the moss. Beyond the broken contacts, old windings still hold their shape.

You have a patched coat, a small tool, and room in your pack.

Somewhere below, the Coilkeeper is tending a path.)";
inline constexpr const char* firstTrace="Roots have filled a gap between two broken contacts. Beneath them, a thin copper line catches the light. Something has passed this way without leaving the ground disturbed.";
inline constexpr std::array<const char*,3> traceActions {{"CLEAR ROOTS / TWIG BLADE","SETTLE / MOSS CAPE","FOLLOW A ROOT / ROOT TOKEN"}};
inline constexpr std::array<const char*,3> traceResults {{
"You lift a few roots and trim a narrow opening. The copper line continues beneath them. You leave the living ends in the damp soil.",
"You settle beside the contacts. In time, the moss resumes its small movements. A root bends towards a gap you had mistaken for a shadow.",
"The root through your token leans towards the buried line. You follow the living curve until the ground opens beneath a fallen contact."
 }};
// Stable route ordinals match the three persisted calling indices.
inline constexpr std::array<const char*,3> callingNames {{"WEAVER","CHANNELER","LISTENER"}};
inline constexpr std::array<const char*,3> routeIds {{"broken_crossing","charged_contact","answering_hollow"}};
inline constexpr std::array<const char*,3> routeTitles {{"THE BROKEN CROSSING","THE CHARGED CONTACT","THE ANSWERING HOLLOW"}};
inline constexpr std::array<int,3> routeItems {{12,21,10}};
inline constexpr std::array<const char*,3> routeBlocked {{
"A crossing hangs loose between two contacts. Your pack has nothing fine enough to bind its old loops. A Loom Needle could mend this. Back at camp, you recover one from a repair tin. Equip it as your one tool and return on another recording.",
"A warm line leads to a charged contact beneath the ivy. Your wrap cannot shelter you here. An Insulator Wrap could help. At camp you salvage one from an old maintenance bundle. Equip it as your one wrap and return on another recording.",
"A hollow in the ferrite answers twice. You cannot keep the first reply long enough to compare it. An Echo Stone could help. At camp, a small answering stone turns up among the fragments. Equip it as your one relic and return on another recording."
}};
inline constexpr std::array<const char*,3> routeWaiting {{
"The loops still hang loose. Bring the Loom Needle as your equipped tool on another expedition. Owning it at camp is not enough.",
"The contact still carries warmth. Bring the Insulator Wrap as your equipped wrap on another expedition. Owning it at camp is not enough.",
"The hollow answers, but its replies slip away. Bring the Echo Stone as your equipped relic on another expedition. Owning it at camp is not enough."
}};
inline constexpr std::array<const char*,3> routeResults {{
"You pass the Loom Needle through the old loops. The repaired crossing holds without hiding its break. Beyond it, roots weave through the Underbus Gardens. You mark a path worth returning to.",
"Sheltered by the Insulator Wrap, you follow the charged contact to a warm ceramic shelter. Rain left pale marks on its walls long ago. A path towards the Ceramic Rain begins here.",
"The Echo Stone keeps the first reply. The second has a different ending. Beyond the hollow, a pale shoot answers in turn. You mark the way towards the Memory Orchard."
}};

}
