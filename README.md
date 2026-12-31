# Aeolia

A Vulkan game engine written from scratch in C++. Linux only for now.

**Status:** Very early! Do not expect much from it yet. I'll attach a picture in here once I think it's ready for one.

## Building

soon

## Architecture

![image](docs/architecture.png)

## My motivation to work on this project (lots of yap ahead)
Ever since the 24th of december in 2025, I've been watching the streamer tokyospliff on youtube, working on his own game engine.
I have never worked with any graphics api before. The only thing closest to one I have used before, was SFML. Though I decided, game dev wasn't for me. That is also why I really just watched the streams alongside whatever I was doing, without even being interested in the field of developing he was working in. Though a few weeks later I figured, I would just try out https://learnopengl.com for fun, since tokyospliff has mentioned it several times, and I had nothing to do at that time anyways. When I had rendered my first triangle in OpenGL in a few hours, I was happy, even though I did not understand a single thing about what I was doing. I kept following the tutorials on the website until i had a 3D scene rendered and I got texture loading working.
I really did enjoy being able to visually see what I achieve, so I figured, that maybe graphics programming is something for me. I can simply put more time into developing and continuously learning more and more every day. 
Soon enough, I already knew, I would want to learn vulkan asap. The fact that opengl abstracts everything away and is not explicit, also using a hidden state machine, kind of ruined it to me as its api did not seem enjoyable to work with itself. So I picked it up, learning about how modern graphic apis all work under the hood (essentially continuously feeding your gpu). Many things I knew from opengl already, though the vulkan boilerplate was terribly steep learning curve.
By far, I still don't know all of the vulkan api and also most likely won't in the next few years, but it is much more enjoyable to work with, than legacy apis.
A few months later, I thought I'd want to learn more about all of graphics programming by just working on something big (which everyone who seriously wants to learn, should consider).
Thus I decided to write a game engine. (Though surprisingly, I seemed having more trouble with architecture and design, rather than the vulkan api)

Right now, this project is still in an extremely early stage, and doesn't even implement all the necessary stuff yet. I work on it on and off, which really shows in my commit history I think.
AGAIN: THIS IS NOT PRODUCTION READY. As I'm writing this engine (or rewriting it, as I have SEVERAL times), I am still learning more about graphics programming.

## How I use AI
I do not use AI to write the engine code for me at all (okay except for the initial f.. CMakeLists). Though I sometimes use AI as a teacher for topics in graphics programming or graphics APIs, which I either cannot find enough documentation on, or genuinely don't understand.
The whole point of this project is for me to learn, thus I wouldn't really profit from copying code I don't understand
