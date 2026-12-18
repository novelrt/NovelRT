# Easy Guide for Absolute Beginners

### Introduction

I'm writing this beginner guide for people who, like me, know almost nothing about code, computers, and GitHub, but who want to use this game engine to create visual novels. If you already have an understanding of the above, please instead refer to the [intermediate guide](https://novelrt.readthedocs.io/en/latest/Build.html).

Novel RT does not run like your typical game engine. The biggest difference that you’ll notice straight away is that it does not have an editor. It runs off a series of code scripts that can be written in Notepad, and strings those scripts together into a game. This will sound intimidating to users who have never touched scripts or code before in their lives, but this guide - written by an artist who had never touched scripts or code before in her life - will hopefully demystify this process, make it seem less intimidating and show NovelRT to be the easy and accessible game engine that it truly is.

### Downloading and Installing the Engine (Windows)

- Download the latest version of the engine from [the NovelRT GitHub](https://github.com/novelrt/NovelRT) by clicking on the latest release, which is located on the right side of the page (you might have to scroll down a little).

- On the latest release page, scroll down to the bottom and click on the Windows version under "assets" and save the file in a folder of your choice.

- Locate the file in your windows file browser. It is compressed, so we'll need to decompress it. Right click it and select "extract all" from the drop-down menu and choose a location to save the now uncompressed folder.

The engine is now downloaded and installed!

### Using the Engine

In the Introduction section of this page, I mentioned how Novel RT does not have an editor. What I meant by this, was that the engine is everything you see here. A series of folders all doing things to create a game, it's pretty neat!

Make a copy of the uncompressed folder. Select the file and hit `Ctrl C` followed by `Ctrl V` to duplicate it. This will be your project folder, so rename it to something appropriate. If you're just wanting to play around with the engine for now, you can call it something like "Novel RT Test." 

Within that folder, the folder you will want to concern yourself with for now is the **Bin** folder. This folder contains the actual application that will become your game. Locate **VisualNovel** (which is a .exe file, also known as an application) in the Bin folder and double click it to run it. 

A new window will open up with a very short and very basic showcase of the engine so you can get an idea of how it works. We will be using this as a jumping-off point to start our own game.

### How to Make a Visual Novel in Novel RT

#### Scripts

NovelRT runs off a series of scripts written in lua, which is a coding language. As someone who doesn't know how to code at all, I can promise that this is MUCH easier than it sounds, and you'll be surprised by how quickly you will pick this up. Don't be scared, you'll be OK, I am here to hold your hand!

Within the Bin folder, is another folder called **Resources.** This folder is the one we'll be spending the most time in.

The **VNConfig.json** file is the thing that actually makes the visual novel work, it is the most important file. I find that it's helpful to think of this as a kind of "masterdoc" that controls all the other, smaller files.

If we open up the VNConfig file in Notepad, we see everything that is currently in our visual novel, VisualNovel.exe.

`"scriptPath": "Scripts/Sample.lua"` This is the script "sample.lua" which is within the "Scripts" folder within the Bin.

`"backgroundImagePath": "Images/SampleBG.png"` The background for this script is "SampleBG" which can be found in the Image folder within the Bin.

Each script can only have one background, so if you need to change the background, you'll have to create a new script as well.

Let's go to the Scripts folder and open up the Sample script in Notepad. If we read through it and try very hard not to get intimidated by code and numbers, we can start to see that the script matches up with the example that played when we ran VisualNovel.exe earlier. With some editing, we can turn this into our own original visual novel.

#### Lua Code Quick Tutorial

So looking at our sample script, at the top of the script is code for all of the speaking characters and their sprites.

This code creates a narrator, who doesn't have a sprite.

```

local narrator = speaker "narrator" { }
```
This code creates our first character, Novel-chan, as well as setting up her default sprite.

```

local novelchan = speaker "Novel-chan" {
  pose = 'default',
  poses = {
    default = {
      sprite = "Images/novel-chan.png",
      position = { 0, 0 },
      scale = { 1, 1 }
```

We can add more poses by adding more code. You can learn independently why the code is this way if you want to, but it is enough to literally just copy the existing code and change things to how you want them to be.

```

    },
    startled = {
      sprite = "Images/novel-chan.png",
      position = { -0.5, 0 },
      scale = { 1, 1 }
```

This code takes the existing default pose but turns it into a startled pose by changing the positional data.

We could add another pose:

```

    },
    turnintomilk = {
      sprite = "Images/Milk.png",
      position = { -0.0, 0 },
      scale = { 1, 1 }
```

This code will, if evoked, turn Novel-chan into milk! "turnintomilk" is the name for this pose, and then all we've done is changed the code to pull up the Milk image from the Images folder, rather than the novel-chan sprite.

You can have as many poses as you like, just be sure to set your default pose, and make sure to type the image names exactly as they appear - this code is case sensitive! A common pitfall is to forget to include `Images` in the `sprite = "Images/novel-chan.png",` code, so try not to forget that.

**Important to Remember**
- Lua code is case sensitive.
- The spaces matter.
- what you call the pose does not have to match the actual image file name.
- Multiple characters can use the same PNG, for example, all characters could have their own "disappear" pose that all use the same transparent PNG file.


#### Images

- "Sprite" is a game development word that basically just means 2D image.
- NovelRT will only work with PNG images
- It is recommended to have a transparent PNG in the Images folder. By setting a sprite pose to be a transparent PNG, it will make the sprite disappear from the scene.
- Images are tied to dialogue
- only one bg per script


#### Dialogue

- Sprite changes are tied to speech

