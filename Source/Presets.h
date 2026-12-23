#pragma once
#include <utility>
#include <vector>

// Values are in the parameters' own units; anything not mentioned goes to its default.
struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

inline const std::vector<Preset>& factoryPresets()
{
    // types: 0 garden 1 lab 2 PVC 3 pool 4 vacuum 5 fire 6 aquarium 7 copper 8 drainpipe
    // plumbing: 0 one 1 side by side 2 end to end 3 mid+side 4 both    fill: 0 air 1 helium 2 heavy 3 water
    static const std::vector<Preset> p {
        { "Hardware Store Trip",   {} },
        { "The 1971 Box",          { {"typeA",1},{"typeB",1},{"lengthA",15.82f},{"lengthB",18.08f},{"sockA",95},{"sockB",95},{"speaker",0},{"mic",1},{"tidy",90} } },
        { "Both Coils, Joined",    { {"typeA",1},{"typeB",1},{"lengthA",15.82f},{"lengthB",18.08f},{"sockA",95},{"sockB",95},{"speaker",0},{"mic",1},{"tidy",90},{"plumbing",2} } },
        { "Band Practice",         { {"typeA",0},{"typeB",2},{"lengthA",50},{"lengthB",31},{"sockA",20},{"sockB",40},{"speaker",1},{"mic",1},{"tidy",10},{"drive",9},{"plumbing",4} } },
        { "Vocal Thickener",       { {"typeA",1},{"typeB",0},{"lengthA",17},{"lengthB",24},{"sockA",90},{"sockB",90},{"tidy",75},{"wiggle",18},{"wiggleRate",0.35f},{"mix",38} } },
        { "Snare Down a Drain",    { {"typeA",8},{"typeB",2},{"lengthA",22},{"lengthB",37},{"sockA",5},{"sockB",10},{"speaker",4},{"mic",2},{"plumbing",4},{"mix",40} } },
        { "Fifty Feet of Slap",    { {"typeA",3},{"typeB",3},{"lengthA",92},{"lengthB",104},{"sockA",70},{"sockB",70},{"tidy",50},{"mix",45} } },
        { "Plumber's Nightmare",   { {"typeA",7},{"typeB",2},{"lengthA",9},{"lengthB",14},{"sockA",0},{"sockB",0},{"kinkA",55},{"kinkB",40},{"kinkAtA",31},{"kinkAtB",68},{"plumbing",2},{"tidy",30} } },
        { "Leaky Hose",            { {"typeA",0},{"typeB",0},{"lengthA",240},{"lengthB",180},{"holesA",6},{"holesB",5},{"plumbing",4},{"tidy",70},{"mix",45} } },
        { "Hoover Chirp",          { {"typeA",4},{"typeB",4},{"lengthA",40},{"lengthB",47},{"sockA",10},{"sockB",10},{"again",45},{"mix",45} } },
        { "Helium Party",          { {"typeA",0},{"typeB",6},{"lengthA",60},{"lengthB",90},{"fill",1},{"sockA",15},{"sockB",15},{"tidy",0},{"again",50} } },
        { "Water Still In It",     { {"typeA",0},{"typeB",3},{"lengthA",18},{"lengthB",13},{"fill",3},{"sockA",30},{"sockB",30},{"wiggle",25},{"again",35} } },
        { "Heavy Gas, Heavy Heart",{ {"typeA",8},{"typeB",5},{"lengthA",70},{"lengthB",95},{"fill",2},{"sockA",10},{"sockB",30},{"wiggle",20},{"again",55},{"plumbing",3} } },
        { "Tin Can Telephone",     { {"typeA",6},{"lengthA",12},{"plumbing",0},{"speaker",3},{"mic",4},{"tidy",0},{"drive",12},{"mix",100} } },
        { "Festival Tannoy",       { {"typeA",5},{"typeB",3},{"lengthA",150},{"lengthB",210},{"speaker",2},{"mic",0},{"drive",14},{"tidy",20},{"plumbing",4},{"garden",35},{"mix",55} } },
        { "Dub in the Shed",       { {"typeA",3},{"typeB",0},{"lengthA",200},{"lengthB",133},{"sync",6},{"sockA",60},{"sockB",60},{"again",72},{"wiggle",22},{"drive",6},{"tidy",45},{"mix",42} } },
        { "Hot Day, Loose Hose",   { {"typeA",0},{"typeB",0},{"lengthA",30},{"lengthB",33},{"sun",50},{"wiggle",70},{"wiggleRate",1.7f},{"mix",50} } },
        { "Hosepipe Ban",          { {"typeA",7},{"typeB",7},{"lengthA",3.2f},{"lengthB",4.8f},{"sockA",0},{"sockB",0},{"again",96},{"tidy",0},{"mix",60} } },
        // added in 0.2; the list only grows at the end, because sessions remember presets by position
        { "A Mile of Hose",        { {"typeA",0},{"typeB",2},{"lengthA",5280},{"lengthB",3960},{"sockA",90},{"sockB",90},{"tidy",70},{"mix",45} } },
        { "Two Telephones",        { {"typeA",6},{"typeB",0},{"lengthA",24},{"lengthB",210},{"ownEnds",1},{"speaker",5},{"mic",13},{"speakerB",6},{"micB",7},{"tidy",10},{"drive",8},{"mix",55} } },
        { "Bells in the Loft",     { {"typeA",7},{"typeB",7},{"lengthA",41},{"lengthB",67},{"sockA",0},{"sockB",0},{"ownEnds",1},{"speaker",13},{"mic",2},{"speakerB",12},{"micB",1},{"again",40},{"tidy",0},{"mix",45} } },
        { "Pew Pew",               { {"typeA",4},{"typeB",4},{"lengthA",120},{"lengthB",170},{"sockA",0},{"sockB",0},{"speaker",13},{"mic",2},{"again",65},{"mix",50} } },
        { "Party Next Door",       { {"typeA",5},{"typeB",8},{"lengthA",35},{"lengthB",52},{"speaker",9},{"mic",8},{"plumbing",4},{"drive",8},{"mix",100} } },
        { "Listen to the Sea",     { {"typeA",8},{"typeB",3},{"lengthA",320},{"lengthB",470},{"ownEnds",1},{"speaker",13},{"mic",11},{"speakerB",7},{"micB",12},{"again",68},{"wiggle",30},{"garden",30},{"sockA",20},{"sockB",20},{"mix",45} } },
        { "Robot in the Pipes",    { {"typeA",2},{"typeB",4},{"lengthA",12},{"lengthB",19},{"plumbing",2},{"ownEnds",1},{"speaker",11},{"mic",10},{"speakerB",3},{"micB",13},{"sockA",0},{"sockB",10},{"again",50},{"tidy",0},{"mix",70} } },
        { "Half a Bar Away",       { {"typeA",3},{"typeB",0},{"lengthA",300},{"lengthB",225},{"sync",10},{"sockA",70},{"sockB",70},{"again",55},{"mic",9},{"tidy",40},{"wiggle",15},{"mix",42} } },
        // added in 0.3
        { "Bees!",                 { {"typeA",0},{"typeB",2},{"lengthA",60},{"lengthB",95},{"fill",11},{"speaker",13},{"mic",2},{"again",45},{"wiggle",25},{"tidy",10},{"mix",50},{"level",-4} } },
        { "Honey Drip",            { {"typeA",7},{"typeB",2},{"lengthA",900},{"lengthB",420},{"fill",7},{"again",60},{"speaker",13},{"mic",5},{"mix",50} } },
        { "Shaken Lemonade",       { {"typeA",6},{"typeB",3},{"lengthA",18},{"lengthB",27},{"fill",6},{"sockA",10},{"sockB",10},{"wiggle",35},{"wiggleRate",3},{"tidy",10},{"mix",50} } },
        { "Ice Pipes",             { {"typeA",7},{"typeB",2},{"lengthA",75},{"lengthB",118},{"fill",10},{"sockA",0},{"sockB",0},{"again",88},{"speaker",13},{"mic",2},{"tidy",0},{"mix",45} } },
        // added in 0.5
        { "Bees and Honey",        { {"typeA",0},{"typeB",7},{"lengthA",40},{"lengthB",75},{"plumbing",2},{"ownEnds",1},{"speaker",13},{"mic",2},{"speakerB",13},{"micB",2},{"fill",11},{"fillB",7},{"tidy",5},{"mix",50},{"level",-4} } },
        { "Copper in D",           { {"typeA",7},{"typeB",7},{"lengthA",25},{"lengthB",37.5f},{"sync",38},{"sockA",15},{"sockB",15},{"speaker",13},{"mic",2},{"mix",45} } },
        { "Shed Organ",            { {"typeA",2},{"typeB",8},{"lengthA",25},{"lengthB",50},{"sync",45},{"sockA",0},{"sockB",10},{"plumbing",3},{"garden",40},{"weather",3},{"speaker",13},{"mic",2},{"mix",50},{"level",-2} } },
        { "Left, Right, Left",     { {"typeA",5},{"typeB",2},{"lengthA",12},{"lengthB",20},{"boot",3},{"drive",6},{"speaker",8},{"mic",6},{"plumbing",4},{"mix",80},{"level",5} } },
        { "Rain on the Pipes",     { {"typeA",7},{"typeB",2},{"lengthA",25},{"lengthB",37.5f},{"sync",45},{"sockA",0},{"sockB",0},{"garden",75},{"weather",1},{"speaker",13},{"mic",2},{"mix",50} } },
        { "Over the Fence",        { {"typeA",0},{"typeB",5},{"lengthA",30},{"lengthB",55},{"plumbing",4},{"garden",60},{"tidy",20},{"mix",45} } },
        { "Colander",              { {"typeA",2},{"typeB",2},{"lengthA",280},{"lengthB",340},{"holesA",5},{"holesB",5},{"hole1A",12},{"hole2A",25},{"hole3A",37},{"hole4A",62},{"hole5A",87},{"hole1B",19},{"hole2B",31},{"hole3B",50},{"hole4B",69},{"hole5B",81},{"speaker",13},{"mic",2},{"mix",45} } },
    };
    return p;
}
