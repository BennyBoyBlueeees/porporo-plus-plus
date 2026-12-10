Python rewrite overway. For now, enjoy the last moments of the original porporo source.

# Porporo++
A attempt to bring the original [Porporo](https://git.sr.ht/~rabbits/porporo/) up-to-date.
## What?
Yup.
## Why?
Because I really like the idea behind it, and it'd make using the Varvara ecosystem a bit easier. Plus, I could put it on a Raspberry Pi with DietPi setup to autoboot it, and that'd let me get my coding fix without being tempted by the distraction ouroboros of the Internet.
## How?
I'm currently trying to rewrite the Uxn/Varvara cores in Python.
## Is it going well?
No.

## Are there any important differences from the original Porporo implementation?
Well, the main important difference is that sending commands to Porporo itself has been moved from device 1 to device D (port 0x10 -> port 0xD0, port 0x11 -> port 0xD1, etc, etc.), since device 1 is the console.

## Hey, I noticed a bug and I know how to fix it, should I make a pull request?
YES YES YES PLEASE I BEG OF YOU

## TO-DO
- Fix up the last bugs from the great Uxn2 port-over.
- Figure out some kind of system to stop the entirety of Porporo from locking up when a program does an infinite loop
- Maybe figure out an elegant way to display an instance's console on screen? Like a transparent overlay over the screen? Or being able to attach log.rom to an instance?
- How will you pass command line arguments to apps? Should there be some kind of modified version of M/PC that allows that? Or some other terminal implementation? Or something else entirely?

## Credits
- Hundred Rabbits for Varvara/Porporo
- max22- for uxn.py
