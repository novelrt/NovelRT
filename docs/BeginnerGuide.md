# Easy Guide for Absolute Beginners (Windows)

### Introduction

I'm writing this beginner guide for people who, like me, know basically nothing about code and computers, but who want to use this game engine to create visual novels. If you already have an understanding of the above, please instead refer to the [intermediate guide](https://novelrt.readthedocs.io/en/latest/Build.html).

NovelRT does not run like your typical game engine. The biggest difference that you’ll notice straight away is that it doesn't have an editor; there is no program to open in order to make your game, it runs off a series of code scripts that can be written in Notepad (or another coding program), and those scripts run together as a game.

Much of this will sound intimidating to users who have never touched scripts or code before in their lives, but this guide - written by an artist who had never touched scripts or code before in her life either before now - will hopefully demystify this process, make it seem less intimidating and show NovelRT to be the easy and accessible game engine that it truly is.

### Downloading and Installing the Engine

- Create a folder anywhere you like on your PC and call it NovelRT. This will be where your engine is stored.

- Download the latest version of the engine from [the NovelRT GitHub](https://github.com/novelrt/NovelRT) by clicking on the **latest release,** which is located on the right side of the page (you might have to scroll down a little).

- On the **latest release** page, scroll down to the bottom and click on the Windows version under **"assets"** and save the file in a folder of your choice.

- Locate the file in your windows file browser. It is compressed, so we'll need to decompress it. Right click it and select **"extract all"** from the drop-down menu and in the popup menu, choose your NovelRT folder as the destination.

The engine is now downloaded and installed!

### Using the Engine

In the Introduction section of this page, I mentioned how NovelRT does not have an editor. What I meant by this, was that the engine is everything you see here. A series of folders all doing things to create a game, it's pretty neat!

Make a copy of the NovelRT folder. Select the file and hit `Ctrl C` followed by `Ctrl V` to duplicate it. This will be your project folder, so rename it to something appropriate. If you're just wanting to play around with the engine for now, you can call it something like "NovelRT_Test." Try to avoid using spaces in your folder names as this can break the engine; use underscores instead.

The reason we have two folders, NovelRT and NovelRT_Test, is because the NovelRT folder is the pure unedited version of the engine that we can refer to for sample scripts, and we can also duplicate this folder every time we want to start a new project.

Open up your new duplicated folder. Within here, the folder you will want to concern yourself with for now is the **Bin** folder. This folder contains the actual application and all of the scripts and images that will become your game. 

Locate **VisualNovel** (which is a .exe file, also known as an application) in the Bin folder and double click it to run it. 

A new window will open up with a very short and very basic showcase of the engine so you can get an idea of how it works. We will be using this as a jumping-off point to start our own game.

### How to Make a Visual Novel in NovelRT

#### Scripts

NovelRT runs off a series of scripts written in lua, which is a coding language. Script in this context basically just means a document with code in it. As someone who doesn't know how to code at all, I can promise that this is MUCH easier than it sounds, and you'll be surprised by how quickly you will pick this up. Don't be scared, you'll be OK, I am here to hold your hand! Writing lua for our purposes is pretty much just writing words in a specific order, you'll see!

You can write your scripts in Notepad which is already installed on your PC, but I highly recommend downloading a dedicated program. Many people use Microsoft's Visual Studio, but if you wish to escape their AI features, I'd recommend Codium. You can download the user installer [here](https://github.com/VSCodium/vscodium/releases)

The main reason to use Codium or another coding program, is that while Notepad does work, it doesn't show you which line of code you're on, and everything is the same colour. Codium, and programs like it, automatically colour co-ordinate things in such a way that makes this process significantly easier.

Now, let's look at how this lua code works!

#### An Important File: VNConfig.json

Within the Bin folder, is another folder called **Resources.** This folder is the one we'll be spending the most time in.

Opening up the Resources folder, we can see one of our most important files: the **VNConfig.json** file. This is the thing that actually makes the visual novel work. I find that it's helpful to think of this as a kind of "masterdoc" that pulls from all the other, smaller files to string together a game.

If we open up the VNConfig file in Codium (or Notepad, but I'll be saying Codium from here on out), we see everything that is currently in our sample visual novel, VisualNovel.exe.

```
 [
    {
     "scriptPath": "Scripts/Sample.lua",
     "backgroundImagePath": "Images/Titlesmall.png"
   }
 ]
```

So far, there's not much here:

```
"scriptPath": "Scripts/Sample.lua"
```
This means that the game will read the script "sample.lua" which is within the **Scripts** folder within the **Bin** folder.

```
"backgroundImagePath": "Images/SampleBG.png"
```
This means that background for this script is "SampleBG" which can be found in the **Image** folder within the Bin.

Each script can only have one background, so if you need to change the background, you'll have to create a new script as well.

A meatier version of this VNConfig.json with a few scenes joined together will eventually look something like this

```
 [
    {
     "scriptPath": "Scripts/Prologue.lua",
     "backgroundImagePath": "Images/PrologueBG.png"
    },
 
   
    {
     "scriptPath": "Scripts/Scene1.lua",
     "backgroundImagePath": "Images/Scene1BG.png"
    },
 

    {
     "scriptPath": "Scripts/Scene2.lua",
     "backgroundImagePath": "Images/Scene2BG.png"
    },
 

    {
     "scriptPath": "Scripts/Scene3.lua",
     "backgroundImagePath": "Images/Scene3BG.png"
    }
 ]
```

**IMPORTANT NOTES**
- The `[]` brackets only appear at the start and the end of the entire script.
- The code is case sensitive, make sure that your file names for your scripts and your images are correctly corresponding to what you write here.
- The thing you are most likely to forget: add a comma between different scenes. 
- The last scene should not have a comma at the end.


#### Lua Code Quick Tutorial: Your First Script

Let's go to the **Scripts** folder and open up the Sample script in Codium. If we read through it and try very hard not to get intimidated by code - trust the process!! - we can start to see that the script matches up with the example that played when we ran VisualNovel.exe earlier. With some editing, we can turn this into our own original visual novel.

**Quick, Important Things**
- Lua code is case sensitive
- The indentations are purely for organisation and don't matter. If you forget to indent, it won't break your code.
- Your most common mistakes are likely to be forgetting a comma, misspelling something, or having a lowercase letter where you're meant to have a capital.

So looking at our sample script, for format is as follows:

The code for all of the speaking characters and their poses, sprites and animations goes at the top of the script. The script for the scene goes underneath all of that.

### Setting up Characters and Poses

Let's look at the code line-by-line and see what it's doing:

```
local narrator = speaker "narrator" { }
```
This code creates a narrator, who doesn't have a sprite.

`local narrator` "local" sets up the code to be something that works, "narrator" is what you will type in the script whenever you want this character to begin speaking. You can use any other name here, just whatever you want to use.

`speaker "narrator"` "narrator" is what will appear on-screen to show who is speaking in the game. It's usually a good idea to use a capital letter for names.

The bracket is closed here } because there is nothing to add in terms of pose data or animations.

Now let's create our first character with a sprite:

```
local novelchan = speaker "Novel-chan" {
  poses = {
    default = { sprite = "Images/novel-chan.png" },
    startled = { sprite = "Images/novel-chan.png" }
  }
}
```

Let's go through it line by line:

```
local novelchan = speaker "Novel-chan" {
```
As before, this is what defines your speaker. "Novel-chan" will appear in the visual novel text box, but you only need to write novelchan in the script to get it to work, since that's how we've defined it here.

The { bracket is left open here because we have some things to add, like poses and animations:
```
  poses = {
```

First off, we'll be defining our poses. So we write that on the next line and open a bracket which will contain our poses:
```
    default = { sprite = "Images/novel-chan.png" },
```

- "default" is setting the default pose.
- We then open a bracket to show which sprite we'll be using.
- We write the path: this sprite is contained within the Images folder, followed by the image name.
- **Important:** only PNG files are compatible with this engine.
- Common pitfall: don't forget to capitalise the I in "Images" and match the case of your image name exactly.
- When we're done, we close the bracket and add a comma, because we have more poses to add.

You can string together as many poses as you like, here's an example from my own project:

```
local flora = speaker "Flora" {
   poses = {
   default = { sprite = "Images/01.png" },
   gone = { sprite = "Images/floragone.png" },
   happyhandhip = { sprite = "Images/02.png" },
   shylaugh = { sprite = "Images/03.png" },
   excited = { sprite = "Images/05.png" },
   forlorn = { sprite = "Images/06.png" },
   serious = { sprite = "Images/07.png" },
   concerned = { sprite = "Images/08.png" },
   coy = { sprite = "Images/09.png" },
   worried = { sprite = "Images/10.png" }
  }
}
```
The first word in the pose line is what I'm defining as my choice for how I will write it in the script later. You can do whatever you want here, just try to make it memorable so you know which sprite you want to use.

What you call the pose does not have to match the actual image file name.

A common pitfall is to forget to include `Images` in the `sprite = "Images/novel-chan.png",` code, so try not to forget that.

You can repeat this process for as many speakers and characters as you like.


#### Sprites

"Sprite" is a game development word that basically just means 2D image. It is recommended that you don't make your sprites too large, as this can cause latency. NovelRT runs with a reference resolution of 1080p so a good size for your sprites would be 1500x1500px and then you can scale as necessary. It is a good idea to create test assets and try out sprite sizes before you commit to final art!

NovelRT can currently only have one background PNG per script.


### Setting up Character Animations

This code will use cue commands such as `cue.enter` and/or `cue.animate` to make things happen in your scene.

To set up how your character enters the scene:
```
local enterNovelChan = cue.enter { speaker = novelchan, pose = "default" }
```
We have Novel-chan set to enter in the default pose.
All characters will enter the scene in the middle of the screen when set up this way.

If we want a character's enter cue to be in a different position, we write it like this:
```
  cue.enter { speaker = milk, pose = "default", position = { 0.5, 0 } }
```

Now let's do something a little more complex. We have a startle animation, which will make Novel-chan slide across the screen to the left. The full code for that is as follows:

```
local startle = cue.compound {
  cue.pose { speaker = novelchan, pose = "startled" },
  cue.animate {
    speaker = novelchan,
    property = "position",

    easing = "out_sine",
    duration = 0.4,
    kind = "oneshot",
    value_kind = "offset",

    -0.5, 0
  },
}
```
Let's go through it point by point, it sounds like a lot but it's not too difficult to get used to:

`local startle = cue.compound {`
This is how you combine multiple cues together - or "compound" them, hence the name.

`cue.pose { speaker = novelchan, pose = "startled" },`
Novel-chan's existing pose

`cue.animate {`
This is what we'll use to animate Novel-chan's parameters:

`speaker = novelchan,`
The speaker to use

`property = "position",`
The property of the speaker to animate. Your options for property are `position`, `scale` and `rotation`.

`easing = "out_sine",`
The type of easing you want. You can see animated examples of how each of them work [here.](https://easings.net/)

Valid values are `linear`, `in_quadratic`, `out_quadratic`, `in_out_quadratic`, `in_cubic`, `out_cubic`, `in_out_cubic`, `in_sine`, `out_sine` and `in_out_sine`.

`duration = 0.4,`
The duration of the animation in seconds.

`kind = "oneshot",`
Whether the animation occurs once, jumps back to the beginning and repeats, or cleanly loops back to the beginning.

Valid values are `oneshot`, `repeating` and `looping`.

`value_kind = "offset",`
Whether the value should be interpreted as the final value, or an offset to the current value.
Valid values are `target` and `offset`.

If it is set to "offset", then the supplied X and Y is treated as a distance to travel from the current position.

If it is set to "target", then the supplied X and Y is treated as a final destination instead, as in, this is where they should be when the animation ends.

`-0.5, 0`
The amount to either modify it by in the case of offset, or if its a target, the end position on the screen.


Position requires two values. Rotation needs one value. Colour tinting requires four values.

The full documentation for these options as written by the Monica, the engineer who implemented them, can be found [here.](https://github.com/novelrt/NovelRT/pull/766) 

------

You may notice that I removed a line from the sample code for my example here to keep the example neater for the sake of learning, but the removed line brings me onto my next point:

You can use cue.compound to string together multiple cues. So with the compound command, we can have Milk enter at the same time as Novel-chan is startled, hence the cue.enter line for milk in the sample script.


#### Spinning Animation

```
}

local spin = cue.animate {
  speaker = milk,
  property = "rotation",
  key = "spinning",

  easing = "linear",
  duration = 1,
  kind = "repeating",
  value_kind = "offset",

  2 * math.pi
}
```

This cue for rotation has a `key`, unlike some of the other animations. This exists because, since it is a continuous animation, it will need to be stopped at some point. The key allows us to use `cue.stop_animate`.

#### Stopping an Animation

```
local stopSpin = cue.compound {
  cue.stop_animate {
    speaker = milk,
    key = "spinning"
  }
```
Here, we are defining a way to stop the spinning animation, using the key we defined above.

#### Rotation Animation

```
 cue.animate {
    speaker = milk,
    property = "rotation",

    easing = "linear",
    duration = 1e-5,
    kind = "oneshot",
    value_kind = "target",

    0
  }
```

When it comes to the duration value, the engine does not yet support directly setting a value, so it instead uses a value that will effectively be immediate, which is what `1e-5` means (it's a maths thing). Because this is not a continuous animation, it does not require a key.


#### Colour Tint and Sprite Transparency

We can give a character a colour tint and/or alter the sprite's transparency.

```
  },
  cue.animate {
    speaker = novelchan,
    property = "tint",

    easing = "linear",
    duration = 0.4,
    kind = "oneshot",
    value_kind = "target",
    0.7, 0, 0, 1
  }
```

`0.7, 0, 0, 1` These values represent **red, green, blue** and **alpha (transparency)** in that order. This example creates a slightly desaturated red with no transparency.

If you wanted to add transparency to this value, it would be `0.7, 0, 0, 0.5` which will make the entire sprite 50% transparent and 70% red.

`0,0,0,0.5` would make the sprite 50% transparent without adding any colour tint.


#### Stopping the Colour Tint and Sprite Transparency

To stop the colour tint and sprite transparency, we create a new cue.animate which will revert the sprite back to how it was.

```
local tintrevert = cue.animate {
    speaker = novelchan,
    property = "tint",
    key = "tintrevert",
    easing = "linear",
    duration = 0.4,
    kind = "oneshot",
    value_kind = "target",
    1, 1, 1, 1
}
```
"tintrevert" can be anything you like, as long as you define it on the first line after "local". 

`1, 1, 1, 1` will revert the sprite back to its default state without any added tint or transparency.

#### A List of Cue Commands 

- cue.enter
- cue.exit
- cue.animate
- cue.pose
- cue.compound


As discussed, cue.compound can be used to combine multiple different cues together:

```
}

local what = cue.compound{
  cue.exit { speaker = milk },

  cue.animate {
    speaker = novelchan,
    property = "position",

    easing = "out_sine",
    duration = 0.4,
    kind = "oneshot",
    value_kind = "offset",

    0.5, 0
  }
}
```

Here, you can see that Milk is exiting while Novel-chan is moving.

`local what` "what" is just whatever you want the action to be called. In the sample.lua script, it is evoked right at the end:

```
milk "MOO!"
what()
novelchan "Well, that was certainly weird!"
```

### The "Script" Part of your Script

The bottom half of your lua script will be the "script" of your scene, as in, "script" in the traditional sense as in the dialogue and stage directions and everything a player will see on-screen.

Looking at our sample.lua file, it looks like this:

```
enterNovelChan()
novelchan "Hi! I'm Novel-chan!"
startle()
milk "Moooooo...."
novelchan "Goodness! I didn't know high quality artwork could speak!"
spin()
milk "MOOOOOOOOoooooooo...!"
novelchan "Uh...?"
stopSpin()
milk "MOO!"
what()
novelchan "Well, that was certainly weird!"
```

Let's look at it line by line:

`enterNovelChan()`
The character enters the scene.

`novelchan "Hi! I'm Novel-chan!"`
The speaker (as defined above) + dialogue within quotation marks.

`startle()`
The startle animation that we defined above will play.

`milk "Moooooo...."`
The speaker + dialogue in quotation marks.

`novelchan "Goodness! I didn't know high quality artwork could speak!"`
The speaker + dialogue in quotation marks.

`spin()`
The spin animation will play.

`milk "MOOOOOOOOoooooooo...!"`
The speaker + dialogue in quotation marks.

`novelchan "Uh...?"`
As above.

`stopSpin()`
The spin animation will stop.

`milk "MOO!"`
The speaker + dialogue in quotation marks.

`what()`
This sequence will play.

`novelchan "Well, that was certainly weird!"`
The speaker + dialogue in quotation marks.

Once we've set up all the juicy stuff at the top half of the script, the bottom half of the script is really just writing the words we've defined and combining it with dialogue, it's super easy!


#### Choices

You can create different clickable choices in your visual novel. The sample script creates a **looping choice,** where the script will loop until the player picks the second option:

```

while true do
  narrator
    "This is the first dialog piece."
    "This is the second."

  local chosen = choice "This is a choice" { "Option 1", "Option 2" }
  if chosen == 1 then
    narrator "You chose the first option."
  else
    narrator "You chose the second option."
    break
  end
end
```

`while true` starts the loop, `break` breaks the loop, `end` completes the loop.

Loops can be used for other things too, I would recommend reading up on loops in lua, you can use them in pretty creative ways if you want to get a bit more advanced!

It is also possible to create choices without loops. Here's an example where you get to choose a flavour of ice cream and then move on, rather than looping:

```

narrator "Pick a flavour!"
   local chosen = choice "flavourchoice" { "Strawberry", "Vanilla", "Chocolate" }
   if flavourchoice == 1 then
narrator "gross."
   else if flavourchoice == 2 then
narrator "Good choice!"
   else if flavourchoice == 3 then
narrator "My favourite!"
end

narrator "Let's continue..." 
```

#### General Lua Things

You would be able to get very far by just copying, pasting and changing the sample script; however if you want to get deeper into lua, I recommend checking out the official language documentation [here](https://www.lua.org/manual/5.4/manual.html).

Something worth noting is that the line indentation does not affect code, it's purely for readability. If you want to write it in your own way, that's fine. Ditto leaving spaces in between chunks of code, it won't affect your function.

The squiggly brackets `{}` tell lua that you are making a table, which is basically a box that you can store stuff in. You can put tables inside tables and it's a very flexible feature of lua. If your bracket is open, it must close!

Tables let you access data by numerical index (starting at 1), or by named keys. A key is what we define it as, for example "flavourchoice" is a named key.


### If Your Game is Crashing

You'll know your game has crashed because it won't run. You'll get a little popup telling you roughly what the issue is and what lines of code you should be looking at.

If you're writing your scripts in Codium (recommended), you will see a little X symbol next to a warning sign in the bottom-left corner. Clicking on this will show you what errors are in your code, which is extremely useful in helping you to fix those errors!

Another reason to use Codium or another piece of coding software instead of notepad is that it will tell you which line of code you are using, which Notepad will not.


### Distributing your Game

Currently, NovelRT does not have a web build (though a web build is on the roadmap). The way to share your games right now is the oldschool method: zip your entire folder and share the compressed folder. You can do this by right-clicking your project folder, selecting "compress" and then uploading that compressed folder wherever you like.

### Updating the Software

To update your project to the latest version of NovelRT:  

- Create a folder anywhere you like on your PC and call it NovelRT_VersionX with X being whatever you want to call this version. You could call it its official build name, or you could just call it 2 if this is your first update.

- Download the latest version of the engine from [the NovelRT GitHub](https://github.com/novelrt/NovelRT) by clicking on the **latest release,** which is located on the right side of the page (you might have to scroll down a little).

- On the **latest release** page, scroll down to the bottom and click on the Windows version under **"assets"** and save the file in a folder of your choice.

- Locate the file in your windows file browser. It is compressed, so we'll need to decompress it. Right click it and select **"extract all"** from the drop-down menu and in the popup menu, choose your NovelRT_VersionX folder as the destination.

- Duplicate this folder, as we did when we were first setting it up.

- Rename the duplicated folder to be something appropriate for your project folder.

- Copy your **Resources** folder from your current working project folder that's running the previous version of the engine.

- Delete the **Resources** folder in your new project folder running on the new engine, and replace it with your copied Resources folder.


### If You're Stuck

Need help? Feel free to join the NovelRT [Discord](https://discord.com/invite/V7SgCkm)

Want to submit a bug report? You can do so [here](https://github.com/novelrt/NovelRT/issues)

Learning to code for the first time can definitely be super intimidating, but speaking as someone who thought she would not be able to do this, it definitely is possible, and not as hard as it looks! Just take things slow, read your crash and error reports, and don't be afraid to ask for help. The devs and maintainers are super friendly and eager to help in the Discord so please reach out if you need anything.

Good luck, go make games!