"""What the manual says. The PDF and the web page both print these, so a change here changes both."""
from tables import places, speakers, microphones, machines, chords, presets, version

lead = "A person sits in a room and says a sentence into a tape recorder. They play the recording back into the room, and record that. Then they play <em>that</em> back, and record it. And again. And again."
story = ["The composer Alvin Lucier did this in 1969. The piece is called <em>I Am Sitting in a Room</em>. Every room is kinder to some notes than others, and each time round, those notes gain a little. In the end the words are gone, and what is left is the room, humming.",
         "This plugin does the same thing to whatever you give it, up to 32 times, in rooms you can stretch, tune, join together and slowly squash. It keeps every take, so you can stop wherever it sounds best."]
steps = [("Install it.", "Open the installer and restart your music software. It comes as an Audio Unit, VST3 and CLAP, for macOS 12 or later."),
         ("Put it on a track.", "It is an effect, under AMFAS. Give it a voice, a drum loop, one chord."),
         ("Play something.", "It starts recording at the first sound it hears, and stops when it has a passage."),
         ("Wait.", "That is the piece. If you would rather not, click a box on the shelf.")]

tapes = [(0, "What was said"), (2, "Still words, mostly"), (4, "Somebody opened a door"), (8, "The room is joining in"), (16, "Mostly the room now"), (32, "Only the room")]

place_notes = ["Start here.", "Rings longer than it should.", "Very little happens, slowly.", "A flutter, then a howl.", "Everything turns to spray.", "Fog by take 3.", "The best drones live here.", "Boxy. Good for phone calls.", "Picks a few notes and keeps them.", "Small, so its notes are high."]

moves = [("walls", "Walls", "Drag a side wall, the ceiling, or the foot of the back wall. Each pair of walls has a note, written beside it. Bring them together and it goes up."),
         ("mic", "Speaker and microphone", "Drag them about. Where they stand decides which notes get picked up. Close together, the words last longer. Click one to change it for another."),
         ("sofas", "Furniture", "Soft things soak up sound. An empty room rings longer. A full one is mostly sofa."),
         ("creep", "Walls creep", "The walls move a little between takes, in or out, so the notes slide and never quite settle."),
         ("wander", "Mic wanders", "Somebody keeps nudging the microphone. Each take catches the room differently, so no single note runs away with it."),
         ("clap", "The person", "Click them and they clap. You will hear it whatever else is going on, and it can start a recording. The cat does not like it.")]

routes = [("Stay in room 1", "Room 2 is to let."), ("Move gradually to room 2", "Each take is a little more in the other room."), ("Move halfway through", "Pack up in the middle and carry on next door."), ("Take turns", "Odd takes in one, even takes in the other. Only notes that both rooms like will last."), ("Both, door open", "Every take hears both.")]

tuning = ["A room picks its own notes, and they are rarely the ones in your song. <b>TUNE THE WALLS</b> moves each wall to the nearest place where it sings a note of your chord, then keeps the room to those notes.",
          "The numbers beside the room show where the walls ended up. Whatever you play in, the drone you get out is in key."]

gear = ["It is played through the speaker, caught by the microphone and kept on the tape machine. Then all three happen again to the result.",
        "So small habits become large ones. A telephone at take 1 is a bit thin. By take 8 there is nothing left but telephone."]

tape = [("Passage", "How much it catches, from a quarter of a second to 20 seconds."),
        ("Record when", "At the first sound, when the song starts, or only when you press <b>RECORD</b>."),
        ("Cut to tempo", "Makes the passage an exact length in your song and keeps it in step, from an eighth note to eight bars."),
        ("New take", "Every time round, every 2nd or 4th time, or skip straight to the last."),
        ("Splice", "0% cuts from one take to the next. At 100% it is always melting into the next."),
        ("After the last", "Stay there, start again, or walk all the way back to the words."),
        ("Keep time", "Lines each take up with the start again, so drums stay sharp and only the tone changes. Off is what really happens."),
        ("Turn it over", "Turns the tape over before each take, so every other one is heard backwards."),
        ("Hold the reels", "A hand on the tape. It slows to a stop."),
        ("From the top", "Back to the first take.")]

knobs = [("Takes", "How many times round. Or drag the flag on the shelf."),
         ("Even up", "How much the engineer corrects the tone between takes. At 0% nobody does, and the loudest note wins quickly. Higher, and more of the room survives."),
         ("Wear", "How tired the machine is: hiss, wobble and crunch, added on every take."),
         ("Ears apart", "How far apart the two microphones are. Left and right drift into different notes."),
         ("Mix", "What you put in, against what comes back. At 50% both are at full level."),
         ("Level", "How loud it all is.")]

how = [("Tape", "Catches a passage and works through its takes, one after another. This is the piece. Every take is kept, and saved with your song."),
       ("Live", "Records nothing. What you play goes through every take at once, straight away. One take is a small coloured room. Twenty is a drone that follows your chords. Takes can be a fraction, so 0.7 is a hint of a room.")]

keep = [("Hear one", "Click a box to jump to that take. It walks on from there."),
        ("Keep one", "Drag a box up off the shelf and drop it in your song. It arrives as a sound file. Or right-click it and choose <b>Save it as a WAV file</b>."),
        ("Use your own", "Drop a sound file on the window and it uses that instead of recording."),
        ("Save a preset", "Press <b>SAVE</b> and name it. Yours are kept in your home folder, in <b>Library / Audio / Presets / AMFAS / Again and Again</b>.")]

tries = [("The experiment", "For a voice", ["Living Room, Hi-Fi Cabinet, Good Condenser", "12 takes, a new one every time round", "Say one sentence. Then say nothing"], "Sitting Here"),
         ("Choir in a tank", "For nearly anything", ["Water Tank, tuned to D, Major 7", "18 takes, SPLICE 80%", "Whatever you put in, a choir comes out"], "Choir in the Water Tank"),
         ("One bar, again", "For a loop", ["CUT TO TEMPO: 1 bar, KEEP TIME on", "Bathroom, tuned to E, Minor 7", "8 takes, then it starts again"], "One Bar, Again"),
         ("Closing in", "For dread", ["Bunker, 20 takes", "WALLS CREEP 1.5% in", "Every take is a little higher than the last"], "The Walls Are Closing In"),
         ("Whispers", "For a rumour", ["Telephone, Carbon Button, Dictaphone", "Parked Car, WEAR 70%, 8 takes", "See what the last person heard"], "Whisper Down the Line"),
         ("Moving house", "For a long intro", ["Living Room to Cathedral, moving gradually", "20 takes, SPLICE 70%", "It leaves the sofa behind"], "Moving House")]
assert all(t[3] in [p["name"] for p in presets] for t in tries)

back = ["The rooms start from real acoustics: every low note a box-shaped room can hold, worked out one by one, with echoes off the walls above that. Each take really is played into the room and recorded again. Nothing is faked with a reverb and a fade.",
        "Real rooms are not boxes, and nobody has ever tuned a fridge to C minor. The rest is as honest as we could make it."]
small = ["<b>Source, new versions and problems:</b> github.com/clickysteve/again-and-again", "Copyright (C) 2026 AMFAS. Free software under the GNU AGPLv3: use it, change it and share it, but share your source under the same terms. Music you make with it is yours.", "By AMFAS, allmyfriendsaresynths.com. Built with JUCE. Not connected with Alvin Lucier or his estate. The words on the tape are not his."]
