local narrator = speaker "narrator" { }
local novelchan = speaker "Novel-chan" {
  poses = {
    default = { sprite = "Images/novel-chan.png" },
    startled = { sprite = "Images/novel-chan.png" }
  }
}

local milk = speaker "Milk" {
  poses = {
    default = { sprite = "Images/Milk.png" }
  }
}

local enterNovelChan = cue.enter { speaker = novelchan, pose = "default" }

local startle = cue.compound {
  cue.enter { speaker = milk, pose = "default", position = { 0.5, 0 } },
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
  cue.animate {
    speaker = novelchan,
    property = "tint",

    easing = "linear",
    duration = 0.4,
    kind = "oneshot",
    value_kind = "target",
    0.7, 0, 0, 1
  }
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

local stopSpin = cue.compound {
  cue.stop_animate {
    speaker = milk,
    key = "spinning"
  },

  cue.animate {
    speaker = milk,
    property = "rotation",

    easing = "linear",
    duration = 1e-5, -- We don't yet support directly setting a value, so we use a value that will effectively be immediate.
    kind = "oneshot",
    value_kind = "target",

    0
  }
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
