#pragma once
#include <utility>
#include <vector>

// Values are in the parameters' own units; anything not mentioned goes to its default, except that a room takes the size of its place.
struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

inline const std::vector<Preset>& factoryPresets()
{
    // how: 0 tape 1 live    places: 0 living 1 bathroom 2 wardrobe 3 stairwell 4 pool 5 cathedral 6 tank 7 car 8 bunker 9 fridge
    // speakers: 0 hifi 1 guitar amp 2 radio 3 telephone 4 sub 5 megaphone 6 baby monitor 7 bone    mics: 0 condenser 1 reporter 2 ribbon 3 carbon 4 pocket 5 toy 6 contact
    // machines: 0 studio 1 portable 2 cassette 3 dictaphone 4 answering 5 wire 6 sampler 7 perfect    key: 0 off 1 C    pace: 0 straight there 1, 2, 3 = every 1, 2, 4 passes
    // chords: 0 major 1 minor 2 fifths 3 sus4 4 maj7 5 min7 6 min9 7 pentatonic 8 whole 9 one note
    // route: 0 stay 1 drift 2 halfway 3 alternate 4 both open    end: 0 stay 1 start again 2 walk back
    static const std::vector<Preset> p {
        { "Sitting Here",             {} },
        { "The Room Wins",            { {"takes",32},{"place1",0},{"balance",35},{"splice",60} } },
        { "Just a Little Room",       { {"how",1},{"takes",0.7f},{"pace",0},{"balance",40},{"wear",10},{"machine",0},{"mix",45} } },
        { "Bathroom Mirror",          { {"how",1},{"takes",1.5f},{"pace",0},{"place1",1},{"machine",0},{"wear",15},{"mix",40},{"keepTime",1} } },
        { "Coat Cupboard",            { {"how",1},{"takes",2},{"pace",0},{"place1",2},{"mic",2},{"machine",1},{"wear",40},{"mix",70} } },
        { "Choir in the Water Tank",  { {"takes",18},{"place1",6},{"key",3},{"chord",4},{"balance",70},{"splice",80},{"machine",0} } },
        { "Fridge Organ",             { {"takes",14},{"place1",9},{"key",10},{"chord",1},{"balance",75},{"seconds",4},{"splice",50} } },
        { "Moving House",             { {"takes",20},{"place1",0},{"place2",5},{"route",1},{"balance",60},{"splice",70} } },
        { "Through the Wall",         { {"takes",16},{"place1",1},{"place2",8},{"route",3},{"balance",60},{"wander",20} } },
        { "The Walls Are Closing In", { {"takes",20},{"place1",8},{"creep",1.5f},{"balance",65},{"splice",60} } },
        { "Turn the Tape Over",       { {"takes",10},{"place1",3},{"turnOver",1},{"balance",60},{"seconds",5} } },
        { "Whisper Down the Line",    { {"takes",8},{"speaker",3},{"mic",3},{"machine",3},{"wear",70},{"place1",7},{"balance",20},{"seconds",4} } },
        { "You Have One Old Message", { {"takes",12},{"speaker",2},{"mic",4},{"machine",4},{"wear",80},{"balance",35},{"end",2} } },
        { "One Bar, Again",           { {"sync",7},{"takes",8},{"splice",0},{"keepTime",1},{"place1",1},{"balance",70},{"end",1},{"key",5},{"chord",5} } },
        { "Four Bars of Fog",         { {"sync",9},{"takes",12},{"splice",100},{"place1",4},{"balance",70},{"key",8},{"chord",3},{"machine",2},{"wear",40} } },
        { "Drums in a Tuned Shed",    { {"how",1},{"takes",6},{"pace",0},{"keepTime",1},{"place1",2},{"key",6},{"chord",2},{"balance",80},{"mix",50},{"wear",10} } },
        { "Chord Made of Tiles",      { {"how",1},{"takes",12},{"pace",0},{"keepTime",1},{"place1",1},{"key",5},{"chord",6},{"balance",85},{"mix",60},{"machine",0} } },
        { "Straight to the Drone",    { {"takes",32},{"pace",0},{"place1",4},{"key",10},{"chord",2},{"balance",75},{"seconds",10},{"wear",15} } },
        { "Stairs, Up and Down",      { {"takes",9},{"place1",3},{"end",2},{"splice",70},{"balance",55},{"mic",2} } },
        { "Unsteady Engineer",        { {"takes",18},{"wander",85},{"wear",85},{"machine",5},{"balance",50},{"creep",-0.6f},{"place1",8} } },
        { "Nobody Touch Anything",    { {"takes",32},{"balance",0},{"wear",0},{"machine",7},{"place1",0},{"splice",0} } },
        { "The Furniture Hums",       { {"how",1},{"takes",20},{"pace",1},{"place1",6},{"speaker",7},{"mic",6},{"balance",70},{"seconds",3},{"splice",100},{"mix",70},{"key",1},{"chord",3} } } };
    return p;
}
