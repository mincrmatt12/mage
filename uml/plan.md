---
geometry: margin=0.5in
title: CS246E Final Project Plan
author: Matthew Mirvish
---

# Overall Design

The M-AGE (Matthew ASCII Game Engine, `mage::`) engine roughly follows some version of the entity-component-system idea. The game world is made
up of a bunch of entirely generic entities placed within a scene, which have some components attached to them to give
functionality (such as having visual appearance, having collision, moving around with a velocity and colliding, etc.) The scene
also has some global systems which the entities can inspect (for example, containing global parameters or score).

The engine is structured into a number of sub-libraries which either provide core functionality to the engine (such
as the entity/component objects or renderers) or additional facilities which the programmer may want to use. Only
the core libraries have been planned out in full prior to starting, as the development of common additional facilities
will occur as the need arises during game development proper.

## entity

The `entity` library provides the basic scene, component and entity types. `entity` also provides a few basic event types (see the `event` library), as well
as a `has_bounding_box` type to simplify designing consuming interfaces which need to aggregate bounding volume data.

## `event`

The `event` library provides a generic observer pattern / event source/handler implementation. The design is optimized so that very little memory
is used in each event source/handler object; rather all information about source/handler subscriptions is held in a singleton and only allocated
if anything actually subscribes to an event source. This makes it viable to provide lots of events from objects without worrying about them
becoming unnecessarily large. This is accomplished by having all the `handler` and `source` types virtually inherit from a common base which
holds a unique ID of that source/handler. To prevent clutter, most of the UML doesn't explicitly show the composition and/or inheritance relations
for types using the `source` classes, however types providing methods returning `subscribable` can be assumed to either inherit from `source`
or contain a `source`. Helper adapters are also provided to make forwarding events through a tree easier (`broadcaster`) as well as using lambdas
(`function_handler`)

## `collide` \& `phys`

The `collide` library provides components for declaring colliders for entities, as well as low-level routines
for doing overlap and sweep/scan "move by offset or until hit" operations. The `phys` library provides behaviours
for moving an object according to some velocity with some collision response, as well as behaviours for
calculating that velocity.

## draw

`draw` provides both low-level routines for drawing to canvases of characters, as well as `entity::component` types
for declaring appearances and behaviours for despawning if off screen. Currently absent is a specialized "animator" type
which cycles appearances over time; in practice this will be extremely easy for a game programmer to create themselves (as
a simple behaviour which just updates the relevant renderable's state during its tick() method) and
likely the cycling appearances will require updates to other parts of the entity state anyways.

## ui

`ui` provides the actual backends for interacting with the system (via ncurses/SDL/whatever), as well as a large
helper class for composing the non-game-world parts of the rendered game in an immediate-mode style (and may, time permitting be
extended with routines for doing full immediate-mode UIs a-la ImGui, although for now the game programmer must dispatch
input themselves)

## `math`

`math` contains implementations of basic math types, such as 2d and 3d vectors (although the 3d types are only used for homogeneous coordinates with translation
matrices); 3x3 matrices and AABBs (axis-aligned bounding-boxes).

# Plan

The milestones and deadlines I have set for myself are as follows:

- Makefile setup: Nov 27
- "It draws!": Nov 29

  Enough of the `entity`, `draw`, `ui`, `math` libraries implemented to get a basic demo of a scene drawing with rectangles being rotated around
  with some nontrivial camera transform.
- "It moves!": Dec 3

  Enough of the `collide` and `phys` libraries implemented to allow basic constant-velocity motion to work properly. At this point, `height` should
  start being considered by the `draw` routines as well. The `event` library should be finished by now as it is the basis of tick propagation.
- "It really moves!": Dec 4

  Enough of the `collide` and `phys` libraries are implemented to enable nontrivial motion (bouncing characters, gravity, etc.) as well as potentially
  input handling and forwarding in `ui` to allow for character motion. Since different games require different control schemes, the game programmer is 
  expected to make their own routines for calculating desired velocities of player entities / otherwise responding to input. A default "boring" implementation
  may be provided as part of the engine for helping prototype, though.

  At this point I also expect to have nailed down which two games I'm making: the current plan is one platformer (potentially with interesting gravity
  mechanics or something) and one top-down racing game.
- "Shiny renderer things": Dec 5

  More of `draw` should be implemented by now to deal with color/attribute handling. Texture handling should be implemented. `ui` routines for doing things
  other than just drawing a scene full-screen should exist (i.e. status bars)
- "Racing test": Dec 6

  Some of the racing game should exist by now, including some basic control and collision responses.
- "Platformer test": Dec 7

  The platformer should be playable and allow navigating through the world, in the same way the racing game did the day prior.
- "Stretch goal I: data handling": Dec 8/9

  If time permits, routines relating to data serialization and level saving/loading should be implemented to allow for nontrivial level design. Work on a level
  editor may occur (if so, nicer "ImGui" style widgets should be worked on in `ui`).
- "MVP for games": Dec 10

  Games should be playable and submittable
- Other extra features after the 10th until submission (more efficient spatial indexing in `scene`, the serialization system, sound handling, SDL integration, better level loading/design)
- Report should be done by the 12th

\vspace{\fill}
