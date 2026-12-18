# Easy Guide for Absolute Beginners

### Introduction

I'm writing this beginner guide for people who, like me, know almost nothing about code, computers, and GitHub, but who want to use this game engine to create visual novels. If you already have an understanding of the above, please instead refer to the [intermediate guide](https://novelrt.readthedocs.io/en/latest/Build.html).

Novel RT does not run like your typical game engine. The biggest difference that you’ll notice straight away is that it doesn't have an editor; there is no program to open, it runs off a series of code scripts that can be written in Notepad, and those scripts run together as a game.

Much of this will sound intimidating to users who have never touched scripts or code before in their lives, but this guide - written by an artist who had never touched scripts or code before in her life either before now - will hopefully demystify this process, make it seem less intimidating and show NovelRT to be the easy and accessible game engine that it truly is.

### Downloading and Installing the Engine (Windows)

- Download the latest version of the engine from [the NovelRT GitHub](https://github.com/novelrt/NovelRT) by clicking on the **latest release,** which is located on the right side of the page (you might have to scroll down a little).

- On the **latest release page,** scroll down to the bottom and click on the Windows version under **"assets"** and save the file in a folder of your choice.

- Locate the file in your windows file browser. It is compressed, so we'll need to decompress it. Right click it and select **"extract all"** from the drop-down menu and choose a location to save the now uncompressed folder.

The engine is now downloaded and installed!

### Using the Engine

In the Introduction section of this page, I mentioned how NovelRT does not have an editor. What I meant by this, was that the engine is everything you see here. A series of folders all doing things to create a game, it's pretty neat!

Make a copy of the uncompressed folder. Select the file and hit `Ctrl C` followed by `Ctrl V` to duplicate it. This will be your project folder, so rename it to something appropriate. If you're just wanting to play around with the engine for now, you can call it something like "Novel_RT_Test." 

Within that folder, the folder you will want to concern yourself with for now is the **Bin** folder. This folder contains the actual application that will become your game. 

Locate **VisualNovel** (which is a .exe file, also known as an application) in the Bin folder and double click it to run it. 

A new window will open up with a very short and very basic showcase of the engine so you can get an idea of how it works. We will be using this as a jumping-off point to start our own game.

### How to Make a Visual Novel in Novel RT

#### Scripts

NovelRT runs off a series of scripts written in lua, which is a coding language. As someone who doesn't know how to code at all, I can promise that this is MUCH easier than it sounds, and you'll be surprised by how quickly you will pick this up. Don't be scared, you'll be OK, I am here to hold your hand!

Within the Bin folder, is another folder called **Resources.** This folder is the one we'll be spending the most time in.

Opening up the Resources folder, we can see one of our most important files: the **VNConfig.json** file is the thing that actually makes the visual novel work. I find that it's helpful to think of this as a kind of "masterdoc" that controls all the other, smaller files.

If we open up the VNConfig file in Notepad, we see everything that is currently in our visual novel, VisualNovel.exe.

`"scriptPath": "Scripts/Sample.lua"`
This means that the game will read the script "sample.lua" which is within the "Scripts" folder within the Bin.

`"backgroundImagePath": "Images/SampleBG.png"`
This means that background for this script is "SampleBG" which can be found in the Image folder within the Bin.

Each script can only have one background, so if you need to change the background, you'll have to create a new script as well.

Let's go to the Scripts folder and open up the Sample script in Notepad. If we read through it and try very hard not to get intimidated by code and numbers, we can start to see that the script matches up with the example that played when we ran VisualNovel.exe earlier. With some editing, we can turn this into our own original visual novel.

#### Lua Code Quick Tutorial

So looking at our sample script, at the top is the code for all of the speaking characters and their sprites, so at the start of every script we're going to lay out all of our characters and all of their poses.

This code creates a narrator, who doesn't have a sprite:

```

local narrator = speaker "narrator" { }
```
`local narrator` Here, the "narrator" is what you will type to get the character's dialogue to begin. You can use any other name here, just whatever you want to use.

`speaker "narrator"` Here, the "narrator" is what will appear on-screen to show who is speaking in the game.

Now let's create our first character with a sprite. This code creates Novel-chan, as well as setting up her default sprite, which is novel-chan.png within the Images folder:

```

local novelchan = speaker "Novel-chan" {
  pose = 'default',
  poses = {
    default = {
      sprite = "Images/novel-chan.png",
      position = { 0, 0 },
      scale = { 1, 1 }
```

`novelchan` will be what we type to create dialogue, `Novel-chan` is what will appear in-game.

We can add more poses by adding more code and more images. You can learn independently why the code is this way if you want to, but for our purposes, it is enough to literally just copy the existing code and change things to how you want them to be. So we can change the "default" pose to "startled" and even change its position:

```

    },
    startled = {
      sprite = "Images/novel-chan.png",
      position = { -0.5, 0 },
      scale = { 1, 1 }
```

We could add another pose:

```

    },
    turnintomilk = {
      sprite = "Images/Milk.png",
      position = { -0.0, 0 },
      scale = { 1, 1 }
```

This code will, if evoked, turn Novel-chan into milk! "turnintomilk" is the name for this pose, and then all we've done is changed the code to pull up the Milk image from the Images folder, rather than the novel-chan sprite.

You can have as many poses as you like, just be sure to set your default pose, and make sure to type the image names exactly as they appear - this code is case sensitive!

A common pitfall is to forget to include `Images` in the `sprite = "Images/novel-chan.png",` code, so try not to forget that.

A few poses strung together will look like this:

```

local novelchan = speaker "Novel-chan" {
  pose = 'default',
  poses = {
    default = {
      sprite = "Images/novel-chan.png",
      position = { 0, 0 },
      scale = { 1, 1 }
    },
    startled = {
      sprite = "Images/novel-chan.png",
      position = { -0.5, 0 },
      scale = { 1, 1 }
    },
    turnintomilk = {
      sprite = "Images/Milk.png",
      position = { 0, 0 },
      scale = { 1, 1 }
```

And you can repeat this process for as many speakers and characters as you like.

**Important to Remember**
- Lua code is case sensitive.
- What you call the pose does not have to match the actual image file name.
- Multiple characters can use the same PNG, for example, all characters could have their own "disappear" pose that all use the same transparent PNG file.

#### Sprites

"Sprite" is a game development word that basically just means 2D image. It is recommended that you don't make your sprites too large, as this can cause latency. NovelRT runs at 1080p so a good size for your sprites would be 1500x1500px and then you can scale as necessary. It is a good idea to create test assets and try out sprite sizes before you commit to final art!

In the current version of NovelRT, there is no built-in way to get sprites to disappear from the screen. A workaround for this is to create a transparent PNG and save it to the Images folder. You can then create a "disappear" pose and set the sprite to be the transparent PNG, which will make it disappear until you bring it back with another pose change.

This is a reminder that NovelRT can currently only have one background PNG per script.


#### Dialogue

Returning to the sample script, we can see that dialogue is extremely simple to create in NovelRT

```

novelchan "Hi! I'm Novel-chan!"
milk "Moooooo...."
novelchan:pose 'startled'
novelchan "Goodness! I didn't know high quality artwork could speak!"
```

When the code is dialogue, the format is [character name] + "sentence in quotation marks."

When the code is a pose change, the format is [charactername]:['pose name in single quotations.'] 

Poses have colons, but dialogue doesn't, watch out for that!

The sprite can only change if it is tied to a line of dialogue.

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

#### Adding Multiple Scripts to VNConfig

As mentioned earlier, all of the scripts will run through VNConfig.json which is in the Bin folder. If you want to add more scenes to it, you change the script, change the image, and make sure there's a comma after the last } before the next script. The final script has no } because it's the last one.

```

[
  {
    "scriptPath": "Scripts/Scene1.lua",
    "backgroundImagePath": "Images/BG1.png"
  },
  {
    "scriptPath": "Scripts/Scene2.lua",
    "backgroundImagePath": "Images/BG2.png"
  },
  {
    "scriptPath": "Scripts/Scene3.lua",
    "backgroundImagePath": "Images/BG3.png"
  }
]
```

#### General Lua Things

You would be able to get very far by just copying, pasting and changing the sample script; however if you want to get deeper into lua, I recommend checking out the official language documentation [here](https://www.lua.org/manual/5.4/manual.html).

Something worth noting is that the line indentation does not affect code, it's purely for readability, if you want to write it in your own way, that's fine. Ditto leaving spaces in between chunks of code, it won't affect your function.

The squiggly brackets `{}` tell lua that you are making a table, which is basically a box that you can store stuff in. You can put tables inside tables and it's a very flexible feature of lua. If your bracket is open, it must close!

Tables let you access data by numerical index (starting at 1), or by named keys. A key is what we define it as, for example "flavourchoice" is a named key.


### Distributing your Game

Currently, NovelRT does not have a web build (though a web build is on the roadmap). The way to share your games right now is the oldschool method: zip your entire folder and share the compressed folder. You can do this by right-clicking your project folder, selecting "compress" and then uploading that compressed folder wherever you like.