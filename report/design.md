---
geometry: margin=1in
title: MAGE Design Report
subtitle: CS246E Final Project
author: Matthew Mirvish
colorlinks: true
linkcolor: blue
---

# Introduction

My submission for the final project is "MAGE"^[the Matthew ASCII Game Engine; because if I've poured a week or two of effort into it it's getting my name slapped on it], an entity-component-system based
game engine aimed at creating games with ascii-style graphics. I have created two different games using it; one is called "orber", a top-down collectathon where the player must collect all orbs in each level
while avoiding various hazards. The other is "bouncer" in which the player can only move by gravity or by clicking to launch projectiles which teleport the player wherever they hit the level -- the objective
is simply to reach the end of the level.

# Overview

MAGE is structured as a collection of interdependent submodules, each one in its own subdirectory under `engine/mage`. Each one provides either core functionality (such as the basic entity/component types) or "optional"
functionality that the programmer may wish to use (rendering, collision, physics, canned entities/prefabs, etc.) The `ui_*` modules are special and make up the two backends that MAGE supports: `ncurses` and `SDL2`,
with `SDL2` being preferred for its more flexible input events. The engine also provides a few built-in test programs as well as various "tool" executables which are used during game compilation for things like
generating fonts for the SDL backend, converting human-readable game assets into an optimized binary format, or packaging game assets directly into a C++ source file for inclusion in a binary.

Each game is in its own directory with its own private `Makefile` (the one submitted to Marmoset in the root directory just sets a few variables up correctly and includes the game-specific one), a `src` tree for
game code and a `res` tree for game assets (textures, levels, prefabs). During game compilation (see [Build Infrastructure]) the `res` tree is optionally packaged into the binary (and at the very least a path to
it is defined as a preprocessor macro) to allow the binary to be as self-contained as possible.

# Design

I have extended the requirements with quite a lot of extra features, and it became rather difficult to properly separate them from the description of the entire engine. As a result, I've opted to just explain
everything in one big design section, but with subheadings for the different subsystems.

## Core Engine

The MAGE engine is based on a version of the entity-component-system engine design paradigm. All scenes in the engine are comprised of a tree of "entities" (a concrete final class) where the actual functionality is provided
by a collection of abstract "component" objects -- the only data all entities hold on their own is a local transform (position/rotation/scale), their parent/children entities and their scene.
Components on their own still don't do very much: their only useful entry point is a hook called when attached to an entity, where they can do things like
register event handlers (see [Event System]). The real utility of the component system is how they can be accessed by other code. Each entity keeps track of the derived types (via `typeid`) of all its attached
components in a multimap and provides fast access to them through a `lookup_component(s)<>` method, as well as events for things like "spawned into scene"; "killed"; "component added" and "ticked".

In addition to keeping track of its position/orientation in the world, each entity is also responsible for keeping track of its bounding box. This box is computed as the sum of all the bounding boxes
returned from attached components (each of which may or may not have an associated bounding box). This enables game/engine code to query scenes for "all entities within this box", which is used for things
like drawing to the screen ("get all entities potentially visible on screen") or physics ("find all entities that I could possibly collide with during this tick of motion").

This core functionality is provided by the `entity` submodule. In addition to providing the `entity`, `component` and `scene` classes, it also provides a `game_system` abstract class. These systems act
as the third part of the entity-component-system paradigm and are akin to components but attach to the entire scene. They have many uses: global parameters for a scene (like level names/objectives), global
state for a scene (references/controllers for player entities) or just any other functionality that makes sense to expose outside of a specific `scene` class.

While `entity` _is_ a concrete class, `scene` is not, and games must provide a common `loop` routine that the engine calls on every tick. In order to accommodate the myriad ways in which a game programmer
could want to setup their game's appearance/input, MAGE opts to not provide an object-based framework for defining screen layout/control schemes and instead provides the most generic abstraction of functionality
possible: a virtual method. 

Finally, `entity` also provides a few miscellaneous helpers, including both a `behaviour` subclass of `component` which consolidates the common pattern of running a function on every entity tick (as well as providing a
common mechanism for enabling/disabling those functions) as well as a `has_bounding_box` interface to simplify collecting bounding box information from things other than components (for example it provides a static
`aggregate` method that computes the union of an iterator pair of things implementing `has_bounding_box`).

## Rendering Pipeline

Scene rendering is provided by the `draw` submodule. The rendering pipeline is made up of a number of pieces: 

- declarations of canvases of characters (`canvas`; an abstract interface to allow for efficient representations of subcanvases), z-buffers (for implementing height) and actual character types (with attributes for colouring)
- component types for declaring appearance (`renderer`, which has a collection of `renderables` which do the actual rendering) 
- behaviours for handling despawn-if-offscreen and animated appearance
- different representations of textures (for use in bitmap-like graphics)
- a type for declaring the camera position/orientation as well as a component for attaching one in the local coordinate space of a given entity (used for "player following" cameras)

Instead of providing a polymorphic `renderable` component, MAGE instead provides a single `renderer` component which holds the actual abstract `renderable` subclasses. This is a common pattern in MAGE for one reason:
there's no good way to handle dynamic type lookup with `typeid`. While the engine could provide a "get all components implementing this interface" via `dynamic_cast`, that approach is unacceptably slow and so instead
the engine indexes components by their _most-derived_ type, thus polymorphic components are emulated via a proxy like `renderer`.

Each `renderable` has a bounding box (via `entity::has_bounding_box`) and contains a virtual method to draw itself to a given `render_target`, a type which wraps a `canvas` and z-buffer with transforms to and from
canvas space / local entity space. It also provides a helper template method called `draw_texture_mapped` which allows `renderables` to provide a target box and "shader" routine (converting 0-1 normalized coordinates
inside that box to characters) instead of manually checking which parts of the provided canvas need to be drawn to. Separately, the base `renderable` class has a `enabled` member for making a specific renderable
invisible as well as a `height` member for setting the visual height of the object (which is separate from the collision system).

The rendering pipeline is designed to be called into by an `entity::scene` subclass' `loop` method. After deciding on a location to the draw the scene, the game programmer simply calls `mage::draw::draw_scene` with
the target canvas, a camera and the scene. Alternatively, they can use the `UI` wrapper (see [UI System]). Whichever way the game enters `draw_scene`, it will enumerate all entities within the camera's clipping box,
filter for those which have `renderer` components, collect all the `renderables` contained in them, transform their bounding box into screen space and finally give them a render target with the subregion of the screen
they're expected to draw to.

There are a few built-in `renderable` types: `fill_renderable`, which generalizes the "single character/filled rectangle" appearance (although a specific `point_renderable` may be preferable if the game
programmer wants _exactly_ one character to be drawn, regardless of camera scale) and `texture_renderable` which generalizes the "bitmapped" appearance with an alpha-mapped texture scaled to fill a target
box. The flexibility of the system makes it possible for game programmers to define their own appearances and have them drawn into the scene as normal should they desire.

Textures are implemented as abstract factories for const canvases. This enables multiple different representations of textures to be handled efficiently; game programmers can use the work-intensive "list of character
and positions" approach if they need to, but can usually opt for the "grid of strings with palette" approach -- the different definitions correspond to subclasses of `texture`.

Finally, a few other helper behaviours are provided. One supports the "despawn if offscreen" policy and removes its parent entity (or some parent thereof) if it isn't rendered for a certain duration. This is
_not_ the default in MAGE as most level objects need to stay offscreen indefinitely, whereas only a few types (like bullets) actually need cleanup. It is implemented by a simple countdown which resets when
a "rendered" event is fired from any `renderer` detected on the parent entity. The other helper provided is the `animator` behaviour, which cyclically toggles the `enabled` member of a collection of `renderers` to
emulate a changing appearance.

## UI System

In addition to the scene-oriented rendering system, MAGE also provides a higher level `ui` library. It has two responsibilities, the first being abstracting the underlying input/screen/timekeeping backend from the game programmer.
This abstraction is provided as a number of abstract base classes stored by pointer in a global "environment configuration" object
which other parts of the engine can access. There a few, divided by responsibility: one handles creating a `draw::canvas` for the physical screen and presenting it to the user (`screen_backend::begin_frame` and `screen_backend::end_frame`);
one handles getting keyboard/mouse input and exposing that to the game programmer (`input_backend`) and one keeps track of and regulates the tick (`timebase_backend`). I use separate objects so that the different parts of a backend can
be further swapped out (although right now none of them actually take advantage of this), for example the SDL backend could further specialize its renderer with a hardware-accelerated OpenGL version without rewriting
the input handling code.

In contrast to the rest of the engine, these abstractions aren't particularly event driven. Instead of subscribing to a "key pressed" event, you instead query the global `input_backend` by asking
"what is the state of the 'q'" key, which personally I prefer as it means you don't have to plumb event objects throughout game logic (that being said, there's still a per-frame "keys pressed" list that can be accessed
in case the game wanted to do "type in something" style input where querying would be silly). 

The second part of the `ui` library provides a useful abstraction for composing the visual appearance of a game through the somewhat monolithic `UI` class. It implements a stack-based immediate-mode drawing system, where
the game programmer can descend into/out of subparts of the screen. For example, the screen could be divided vertically by

```c++
UI& ui;
ui.open_hsplit(10);
// draw left part
ui.fill_with_scene_framed(camera, *this);
ui.next_split();
ui.add_text("Sidebar text");
ui.add_text("Line ", 3, " text");
ui.close();
```

however a variety of "panes" are provided, from vertical/horizontal splits to floating subwindows. Internally, the state of the UI object is maintained by a stack of `pane_record` subobjects, each of which
provides a subcanvas and cursor, and draws ornaments (borders/frames) in its constructor -- the UI interface then just manipulates whatever is at the top of the stack.

I went this route (instead of making some retained mode system where you declare the entire layout once and update it) for one big reason: simplicity, both in implementation and in use. Layout is defined
as function composition instead of class creation, which makes it far easier to quickly setup UIs. While the implementation in MAGE doesn't provide any sort of library-assisted cross-frame UI-persistence, it
could be relatively easily added (by tracking the state of the panel stack to create IDs, then putting objects in a map based on that ID -- this is what the hugely popular ImGui library does, for example).

## Event System

MAGE includes an efficient and versatile implementation of the observer pattern in its `event` library. Events (which are of completely arbitrary type) can be generated by instances of `event::source<events...>`
and can be subscribed to by subclasses of `event::handler<event>`. There is also the `event::subscribable<event>` type, which wraps an optional `source` in a copyable type useful for providing interfaces
in classes, as it hides the `fire()` method of `source`. The source/handler types don't directly manage subscriptions, rather they simply store an ID which is looked up in a global event queue object. The advantage
of this approach is that the `source` objects themselves can be extremely small (only 8 bytes) and only allocate any additionally memory when something subscribes to them. Similarly, `event::handler` virtually
inherits from a `handler_base` which is what stores a single ID. 

The subscribed-to/subscribed-from records are stored as sets of IDs so that when a source/handler gets destructed its handlers/sources can be efficiently notified to avoid
dangling references. This also enables O(1) unsubscribing if an event handler's owner keeps a hold of the `event::subscription` token. The global event queue also enables "free floating" event handlers, which are held
by shared pointer in the event queue so long as they're subscribed to something. The event library provides a helper `event::function_wrapper_handler` to wrap a `std::function` into a `event::handler`, as well
as routines for using the "free floating" event handler mechanism with that type in APIs like `make_free_handler()` and `make_one_time_handler()`.

## Physics/Collision System

Collisions and collision-aware motion is implemented by the `collide` and `phys` libraries respectively. `collide` is similar in style to `draw`, in that it provides a `collidable` component which
holds a set of `collider` objects which represent the actual collision of an object. Unlike `draw` and `renderable`, though, `collider` is _not_ an abstract class. The reason is the dreaded double-dispatch
problem: a `collider` must be aware of how to check for collision with any other kind of `collider`. While the visitor pattern could work for this, it seemed much cleaner to just use a tagged-union like
approach -- and a visitor pattern still wouldn't let clients add new collision shapes. The actual shape of a collider is meant to be opaque to clients anyways (which should just use the `overlaps`/`scan` methods), 
so the requirement to `switch` on a "kind" field should be private to the `collider` class, further justifying the lack of a visitor.

`collidable` on its own doesn't do very much: it lets you check what other `collidables` are intersecting with it (possibly offset by some transform), and that's about it. This is enough for basic grid-based motion,
if a game wants to go that route, however the `phys` library provides a much more robust velocity-based motion behaviour called `simulated_motion`. It exposes a public velocity member and at every tick its parent entity will be moved by
that velocity. If the entity runs into another `collidable`, the `response` member is queried for what to do. `response` points to a `collision_response` object which has a public method to determine how
to respond to a collision: whether or not the collision should be ignored, what the remaining component of velocity should be redirected to and whether or not a new velocity should be assigned to the object. It's
also allowed to cause side-effects of its own, which can be used to spawn/kill entities when collisions occur.

While `collision_response` works for a number of "do x when collision between y and z occurs" scenarios, there also cases where we want to be informed when an entity enters a region _without_ impacting its motion.
To accommodate this, `collide` provides a `trigger` behaviour, which inherits from the same base `collider_holder` that `collidable` does and has a similar interface. Instead of making an entity solid, `trigger`
simply monitors for any entities that would be in collision with its `colliders`, and if it sees any it fires off an even that other game code can react to.

The idea of "movements" and "movement specs" are realized in MAGE by manipulating instances of `simulated_motion`. Entities that wish to move in a constant direction can just set `velocity` once at construction
and let `simulated_motion` do the rest of the movement; entities that want to do more interesting things can use other `behaviours` to update `velocity` as they see fit. Player-controlled entities are the
game programmer's responsibility -- the games I've created have a `entity::game_system` responsible for updating the velocity based on input from the `ui` library. MAGE doesn't provide any builtins for
player-controlled entities as each game will likely want its own different control scheme.

One special case of motion is built-in to `simulated_motion` though, and that is gravity. If using `simulated_motion`, the scene _must_ have a `physics_params` system attached to it which stores the global physics parameters,
which is just the gravitational acceleration vector. If a `simulated_motion` has gravity enabled, it is accumulated separately to the main `velocity` and can be manipulated via `reset_gravity` and `add_gravity_impulse` (which
does jumping, for example).

**_The next three sections are mostly bonus features._**

## Data Handling

One of the big tasks that most games have to tackle at some point is data loading and saving. In a lot of games, this comes about as level loading, but can also be things like progress save files. MAGE tries to
help the game programmer by providing a robust data serialization system in the `data` library. It's made up of three layers: the `value_t` layer which is a basic key-value structure (implemented as an
extended `std::variant`, so you get the benefit of visitor pattern access with the ability to do tagged-union style queries), the ADL layer which implements saving/loading of types known at compile time, and
the object layer, which handles serialization of arbitrary polymorphic types with cross-references. 

The `value_t` layer is mostly uninteresting, although it does contain two parsers/serializers: one for a vaguely JSON-like plain-text format and one for a custom binary format. The engine comes with a tool to 
convert between the two. The ADL layer, as its name suggests, is implemented with ADL: any type that wants to be convertible to/from the `value_t` layer should expose a `from_value_t` and `to_value_t` function, 
as well as a default constructor.

The definition of the `from_value_t` and `to_value_t` functions is simplified by the `MAKE_*_LOADER` macros:

```c++
struct my_awesome_type {
   int thing;
   std::vector<double> stuff;
   std::string other = "hi";

   MAKE_POD_FRIEND_LOADER(my_awesome_type,
      POD_FIELD(thing),
      POD_FIELD(stuff),
      POD_OPT_FIELD(other)
   );
};
```

Similar macros exist for enums, as well as a version that works outside of a class definition (but obviously not as a friend function).

The more interesting layer is the object layer. Any object which wishes to be dynamically creatable via the object layer should declare a public type called `params_t` which is directly convertible via ADL (and which
inherits from `params_base`), as well as a static function `create_from_params` that can convert from that parameter object into a new shared pointer to the actual object. If the type supports serialization as well
as deserialization, it can provide a member `serialize_to_params` that constructs a unique pointer to the parameter object. Finally, in a source file, a global object of type `register_serializable<object, base1, base...>` is created
with the name of the object as a parameter.

The object layer enables data of the form 

```
#5 = mage::phys::bounce_response {}

#10 = mage::phys::simulated_motion {
   response = @5
}

#1 = mage::entity::entity {
   position = {x = 4, y = 6},
   components = [@10]
}
```

to be directly loaded into a `serializer` instance, from which queries can be made like "find the single instance deriving from `component`" or "aggregate all instances deriving `entity`". Similarly, in code
a serializer can be passed arbitrary objects via `add_object` and the result serialized out to a `value_t`.

Cross references are handled by the `data::shared_ref` or `data::unique_ref` objects (which are themselves directly convertible by ADL), 
which can be used as `serializer.resolve_reference(ref)` to get a `shared_ptr`, or by constructing from an existing `shared_ptr` during serialization. 
Unique references _are_ supported, but only insofar as verifying only one (de)serialized object refers to it -- it still uses a `shared_ref` for implementation reasons.^[The obvious one is that `shared_ptr<void>`
is a much better behaved class in terms of non-virtual destructors, and the more subtle reason is that during serialization the serializer needs to ensure objects it's writing don't disappear.] This limitation
is the main reason a lot of types that could probably otherwise use `unique_ptr`s wind up using `shared_ptr`s instead (the other reason is sometimes `weak_ptr` is useful).

Internally, the `register_serializable` template creates a subclass of `schema_base` which it then puts into a global registry. The `schema_base` sort of acts as a type-erased factory for both the parameter objects
and the real objects, as well as a source of "is base of" information and type-erased dynamic_cast. This information is required both during loading to check if an object is of the correct type, and also during
saving to check instance identity by address equality in the presence of multiple bases.

`serializer` objects also support "external references", which are like the `@5` syntax for internal references but query a `external_resolver` for the object by name instead of directly creating it through the schema registry.
`serializer` will only let you load const pointers through external references, which allows implementations to cache returned values. The library keeps track of a global "default external resolver" 
which can be set by the game programmer while still allowing specific `serializer` instances to use different resolvers. The main implementer of `external_resolver` (and what most games will set as the default) 
is the asset management system, described next. 

## Asset Management

To support the `data` library, MAGE also includes an `asset` library which acts as a wrapper around `data` with functionality for retrieving blobs of data either from disk or from a "hive" packaged into the executable
during compilation. It also contains a dynamic dispatch system for converting those blobs into actual objects in a manner compatible with `data::external_resolver`. These are handled by the `asset_manager` object,
which contains `raw_asset_provider` instances for converting blobs into objects as well as places to look for blobs (either filesystem paths or pointers to hives). `raw_asset_provider` is type erased and returns
shared pointer to const void, however various template subclasses hide those details away and let consumers on concrete types instead. The engine provides a default global instance of `asset_manager`, however games
are free to make other instances if they want (for example, to implement custom levels).

As an aside, the asset system is the main motivation for how textures are implemented. The game programmer only has to register the texture converter with the asset manager and then
loading textures is as simple as `asset_manager::default_instance().load<draw::texture>("name of texture")`, while the actual texture data is marked up in whatever format is convenient.

## Level Infrastructure & Prefabs

One of the problems with the amount of generality that MAGE provides is that it can become a chore to create simple entities. For example, setting up a simple box filled with a `#` requires:

- creating an `entity`
- creating a `renderer`
- adding a `fill_renderable`
- creating a `collidable`
- adding a `collider`
- finally spawning the `entity`

As a result, MAGE provides a prefab^[as in "prefabricated entity"] system, which is made up of two parts: the `entity_factory` instance and the `instance` object. An `instance` has a list of `entity_factory` objects
which collectively build up a tree of entities, as well as extra components/position information. Instead of doing all the above work to make a box, the programmer can instead just use the `prefab::box` entity factory,
configured however they want. Another built-in prefab is the `border_collision` prefab, which will create an invisible entity with colliders surrounding a given bounding box. This can be used to ensure entities do
not leave the screen for games with fixed cameras.

Also, if a programmer wants to re-use game assets (like a common "bullet" or "level end trigger") or make a generic "enemy spawner" system they can use the `entity_factory` infrastructure. To simplify this sort of
use, an entity factory called `prefab` is provided. It takes in a serialized entity and/or prefab tree and instantiates clones of it on demand. The prefab system also provides helpers for using the `data` library to 
load a collection of entities or `instance` objects into a scene, used in my games to load levels. Combined with appropriate use of the `asset` library, this makes for a very versatile mechanism for defining
level contents.

## Build Infrastructure

MAGE's make system is made up of two `include`-able Makefiles: `engine.mk` and `game.mk`. `engine.mk` is responsible for compiling the engine libraries and archiving them into static libraries, as well as compiling
various tools used during game compilation. One complication is dealing with fonts for the SDL backend: I don't depend on anything being installed on the system, and so two copies of the public domain VGA BIOS fonts
are bundled with the engine and converted to bitmaps during compilation. The resulting bitmaps are then put into generated code and linked into the engine using the `font2src` tool. The other two tools, `bin2text` and
`makehive` are used in conjunction with the asset system to bundle game assets into game binaries while making a release build.

`game.mk` is designed as the main entry point for specific game Makefiles. It uses the targets exposed by `engine.mk` to let game programmers automatically package game assets into their game's binary by just listing
the folders containing assets and their format.

## Other Components

There are a few libraries I have still not described:

- the `math` library, which provides the standard sampling of 2D linear algebra types (`vec2`, `vec3` and `mat3` -- this library uses homogenous coordinates in its affine transforms) as well as a type for
  handling axis-aligned bounding boxes.
- the `util` library, which contains a single type: `util::subrange` which is a highly limited backport of the C++20 `std::ranges::subrange` (since the version available on student linux is broken) used to
  return collections of objects without returning mutable references to their containers.
- the `bhv` library (not shown in the UML) which contains a few `entity::behaviour` subclasses to do common things. One is a generic "dumb motion" component
  which will update an entities position/scale/rotation via a sin/linear/periodic linear function (without querying collision). The second will kill an entity after a specified delay, and the third enables/disables
  behaviours based on the state of a set of `collide::trigger`s.

# Notable Differences from Plan

- Games changed from racing/platforming to the "orber" and "bouncer" examples submitted. I did this because I didn't have any good ideas for either of those games, and also they would have required more creative
  work for a minimally viable product.
- A variety of methods changed name; I probably had reasons at the time but those reasons have evaporated at some point before writing the report (although the bounding volume classes changed names because I failed to
  notice that I had reused the class name as a method)
- A few singletons implemented by static method became external globals.
- The event implementation changed from relying entirely on virtual inheritance to just using it for handlers (to save memory, as each supported event would necessitate a separate vtable)
- The data, asset and prefab libraries were added as bonus features, as was the SDL backend. Originally, I was going to prioritize SDL far less but it turned out to become the core backend because of curses' lack of 
  support for detecting held keys, as well as its poor handling of colour.
- The ability to remove components from an entity was itself removed as it turned out to be unnecessary.
- The design of collision response was adjusted to make the implementation simpler (collision response routines now get given objects representing the situation as _if_ the collision occurred, instead of having to 
  compute it from a passed position, for example).
- A built-in animator class was provided, as it turns out it _is_ rather common for things to change appearance without changing shape, even if the "change" is just tweaking colours.
- Collision types other than box were removed as I didn't get around to working out the math in time.
- The idea of a "rounding mode" for the rendering pipeline was dropped as the two approaches I had considered offering
  looked basically identical in practice.

# Final Question

> What would you have done differently if you had the chance to start over?

I'm tempted to say I should have completely discarded my original design and just gone for a simple obvious implementation of the project requirements. Doing so would have likely taken far less time, resulted
in an engine with more functional `ncurses` support (although in fairness what my engine _does_ provide meets the requirements in that mode) and given me more time to make visually interesting bonus features.
That being said, I also know that if I _had_ gone for a simple design I probably would have written "I should have made it cool" here instead, because once I come up with an interesting idea I have a hard
time letting go of it.

More honestly, I should have started earlier. Some of the engine design still has remnants of prior ideas for bonus features that I didn't get a chance to implement, and it's made what I _have_ finished a bit
weird in places. One of these is the requirement for all entities to have bounding volumes. I had planned with this in mind in case I tried to do an efficient spatial index (probably some kind of quadtree)
which would have required `scene` to know exactly how large every entity is, but in the final engine no such optimization exists. 

Another such remnant is the entire data serialization system: the two stage parameter-object
mechanism is designed entirely around a potential interactive level editor. With some minor tweaking to the `serializer` API, the parameter objects could be exposed directly to an editor module which could
use `dynamic_cast` (or similar mechanisms) to check for some kind of "interact with editor" interface. This would allow for live editing along with the possibility to directly start the engine with the changes.
As it currently exists, the games _do_ support live-reloading of levels via the serialization system, it's just that you have to write them in a text editor instead of with direct graphical feedback (although that's
still orders of magnitude easier than having to recompile every time you change the level, especially because the rest of the game state gets preserved between reloads).

Finally, I probably would have replaced the collidable/collider pair with just a single collider type as it's implemented as a tagged union and not polymorphism. The current API requires shuffling around a lot
of information about entity transforms to deal with local coordinates and is somewhat clunky.

# Final Notes

There are a few miscellaneous logistics things I wanted to point out in the report:

- `valgrind` likes to complain about SDL's use of X11 and OpenGL. I have checked thoroughly and nowhere does my _own_ stuff leak, however depending on the OpenGL driver in use valgrind will still
  complain about various things. Everything my engine uses is handled by shared and unique pointers (including the SDL assets, which are managed by using a custom deleter with unique pointers) and
  so should not be able to leak.
- This project requires a fairly recent compiler to work. The student servers' version of _clang only_ will compile fine, however their version of GCC has some bugs related to class-template-argument-deduction
  in the context of non-type template parameter arguments (specifically, how it deals with it in the presence of dependent names) the fix for which isn't present on the student servers. If you want to compile
  it offline, you'll need at least clang 13 or GCC 12, as well as SDL2, FreeType2 (only used during compilation to read the font data) and of course ncurses (although `orber` does not actually use it)
- If you want to test out the live-level reloading functionality, be aware that the binaries generated will look for content on the filesystem based on where it was _at compile time_ with an absolute path. You
  can use various command line flags to fix this (try `--help`).
- As noted earlier, the fonts used in SDL mode are public domain, however there is slightly more nuance to it than that. The specific packaging (in ttf form) that I've used is licensed under Creative Commons,
  with information present in the `engine/res/font/LICENSE.vga.txt` and `engine/res/font/COPYRIGHT.vga.txt` files.
- The UML PDF is _massive_. So much so that `evince` has a hard time zooming in on it -- if you're using Linux-y PDF viewers, I'd recommend okular to view it.
  Also, the same conventions as used in the plan UML apply: underlined methods are static, italicised are virtual, italicised with `= 0` are pure virtual.
