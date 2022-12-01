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

# UMLs

I originally was going to provide just one UML, but it got unreadable fairly quickly so I've split the diagrams
up by sub-library.

In the UMLs, empty classes are not shown (mostly event types which must be distinct for implementation reasons),
static methods are underlined and virtual methods are _italics_ (pure virtual have `= 0` suffix). To avoid
too much clutter, some overridden methods are not shown; if a type is not marked abstract (name in italics) assume
all of its parents' methods are overridden.

## entity

The `entity` library provides the basic scene, component and entity types. It also provides a facet system, which enables interfaces on components
(as they are stored indexed by most-derived type). While component lookup is designed around retrieving a specific component type (and so 
things like renderers make more sense as a single component type owning a set of polymorphic renderables), the facet system allows for
components to implement generic interfaces (such as "affects entity bounding box" or "editable in level editor") at the expense of slower
lookup (linear search through all components vs. map lookup). `entity` also provides a few basic event types (see the `event` library).

```plantuml
set namespaceSeparator ::
skinparam style strictuml
skinparam groupInheritance 2
skinparam classAttributeIconSize 0

title namespace mage::entity

scene o- entity : 0..*
game_system -o scene : 0..*, indexed by type

entity *-- component : 0..*, indexed by type
component *. facet_base : 0..*, looked up by virtual function

facet_base <|-- affects_bounding_box

abstract class facet_base {
   #{abstract} get_parent_component() : component * = 0
}

class entity {
   #parent: entity *
   #children: vector<entity *>
   #components: multimap<type_index, shared_ptr<component>>

   +lookup_component<is_component Component>(): Component *
   +lookup_component(const type_info&): component *

   +component_count(): size_t
   +component_count<is_component Component>(): size_t
   +component_count(const type_info&): size_t

   +attach_component(shared_ptr<component>)
   +facets_implementing<Facet>() : vector<Facet *>

   +get_bounding_box() : math::aabb

   +world_position() : math::vec2
   +world_transform() : math::mat3
   +local_transform() : math::mat3

   +kill()
   +is_dead() : bool

   +spawn()

   +ticked() : event::subscribable<tick_event>
   +killed() : event::subscribable<killed_event>
   +spawned() : event::subscribable<spawned_event>
}

abstract class component {
   -parent: entity *

   +attach(entity *)
   +get_parent_entity(): entity *

   +lookup_facet<facet Facet>(): shared_ptr<Facet>
   +facet_implemented<facet Facet>(): bool
   +facets_size(): size_t
   +nth_facet(size_t): const type_info&

   #{abstract} on_attach() = 0

   #{abstract} do_lookup_facet(const type_info&): shared_ptr<facet_base>
   #{abstract} do_facet_implemented(const type_info&): bool
   #{abstract} do_nth_facet(size_t): const type_info&
   #{abstract} do_facets_size(): size_t
}

abstract class affects_bounding_box {
   +{abstract} has_bounding_box() : bool = 0
   +{abstract} get_bounding_box() : math::aabb = 0
   +{abstract} bounding_change() : event::subscribable<bounding_change_event>
}

abstract class behaviour {
   #enabled: bool

   +is_enabled() : bool
   +set_enabled(bool)

   #{abstract} tick() = 0
}

component <|-- behaviour

class entity_search_params {
   +only_holding_component: const type_info *
   +only_holding_facet: const type_info *
   +inside_box: math::aabb
   +use_inside_box: bool
}

abstract class scene {
   +run()

   +{static} get_active_scene() : scene&
   +lookup_system<System>() : System&

   +get_entities(const entity_search_params&) : vector<entity *>
   +add_entity(shared_ptr<entity>&&)

   +ticked() : event::subscribable<tick_event>
   +component_added() : event::subscribable<new_component_event>
   +component_removed() : event::subscribable<del_component_event>
   +entity_added() : event::subscribable<new_entity_event>
   +entity_removed() : event::subscribable<del_entity_event>

   #attach_system<System, Args...>(Args&& ...) : System&

   #{abstract} loop() = 0
}

abstract class game_system {
   #parent: scene&

   +game_system(scene&)
}

"event::handler<tick_event>" <|-- timer

class timer {
   +start(int ticks)
   +stop()

   +active(): bool
   +remaining(): int

   +timeout(): event::subscribable<event::empty_event>
}

together {
class new_component_event {
   +comp: component *
}
class del_component_event {
   +comp: component *
}
class new_entity_event {
   +ent: entity *
}
class del_entity_event {
   +ent: entity *
}
}
```

## `collide` \& `phys`

The `collide` library provides components for declaring colliders for entities, as well as low-level routines
for doing overlap and sweep/scan "move by offset or until hit" operations. The `phys` library provides behaviours
for moving an object according to some velocity with some collision response, as well as behaviours for
calculating that velocity.

```plantuml
set namespaceSeparator ::
skinparam style strictuml
skinparam groupInheritance 2
skinparam classAttributeIconSize 0

title namespace mage::{collide, phys}

enum collide::collision_type {
   CollisionBox,
   CollisionCircle
}

class collide::collider {
   +kind: collide::collision_type
   +box: math::aabb
   +height: size_t

   +overlaps(const collide::collider&): bool
   +overlaps(const math::aabb&): bool
   +inside(const math::vec2&): bool

   +scan(const collide::collider& target, const math::vec2& offset, math::vec2& remaining_offset, math::vec2& hit_normal): bool
}

entity::component <|-- collide::collidable 
entity::affects_bounding_box <|-- collide::collidable 

class collide::collidable {
   +add_collider(const collide::collider&): collide::collider&
   +add_collider(collide::collider&&): collide::collider&
   +remove_collider(const collide::collider*)

   +get_colliders(): const list<collide::collider>&

   +overlaps(const collide::collider&): bool
   +overlaps(const collide::collidable&): bool
   +overlaps(const math::aabb&, bool local_coordinates=false): bool
   +inside(const math::vec2&, bool local_coordinates=false): bool

   +get_bounding_box() : math::aabb
   +has_bounding_box() : bool
}

collide::collidable *-- collide::collider

phys::physics_params <|-- entity::game_system

class phys::physics_params {
   math::vec2 gravity;
}

entity::behaviour <|-- phys::simulated_motion

class phys::simulated_motion {
   +velocity: math::vec2
   +collision_response: shared_ptr<const phys::collision_response>
   +has_gravity: bool
   
   #{abstract} tick()
}

enum phys::response_type {
   Ignore,
   StopWithoutResetVelocity,
   Responded
}

abstract class phys::collision_response {
   +{abstract}respond(collide::collidable& moving, collide::collidable& hit, math::vec2 pos, math::vec2 moved_offset, math::vec2& remaining_offset, math::vec2 hit_normal) : response_type = 0
}

phys::collision_response <|-- phys::stop_response
phys::collision_response <|-- phys::bounce_response
phys::collision_response <|-- phys::slide_response
phys::collision_response <|-- phys::event_response

class phys::stop_response {
   +{abstract}respond(...): phys::response_type
}
class phys::bounce_response {
   +{abstract}respond(...): phys::response_type
}
class phys::slide_response {
   +{abstract}respond(...): phys::response_type
}

class phys::event_response {
   +base: shared_ptr<const phys::collision_response>

   +collided(): event::subscribable<phys::collided_event>
   +{abstract}respond(...): phys::response_type
}

entity::behaviour <|-- phys::move_towards_point

class phys::move_towards_point {
   +speed: double
   +target: math::vec2
   
   +reached_target(): event::subscribable<event::empty_event>
   #{abstract} tick()

   -simulated_motion: phys::simulated_motion *
}

phys::move_towards_point o- phys::simulated_motion

phys::simulated_motion o-- phys::collision_response

class phys::collided_event {
   +moving: collide::collidable&
   +hit: collide::collidable&
   +pos: math::vec2
   +normal: math::vec2
   +impact_velocity: math::vec2
   +rebound_velocity: math::vec2
   +chosen_response: phys::response_type
}
```

## `event`

The `event` library provides a generic observer pattern / event source/handler implementation. The design is optimized so that very little memory
is used in each event source/handler object; rather all information about source/handler subscriptions is held in a singleton and only allocated
if anything actually subscribes to an event source. This makes it viable to provide lots of events from objects without worrying about them
becoming unnecessarily large. 

```plantuml

set namespaceSeparator ::
skinparam style strictuml
skinparam groupInheritance 2
skinparam classAttributeIconSize 0
skinparam genericDisplay old

title namespace mage::event


class handler_ref {
   +handler_id: token_pair
   +handler_reg_pos: iterator to source_ref
   +handler_address: void *
}

class source_ref {
   +source_id: token_pair
   +source_reg_pos: iterator to handler_ref
}

class subscription {
   +handler: handler_ref
   +source: source_ref
}

class event_queue {
   +allocate_source_token(): size_t
   +allocate_handler_token(): size_t

   +get_handlers_for(const token_pair& source): list<handler_ref>
   +get_sources_for(const token_pair& handler): list<source_ref>

   +has_handlers(const token_pair&): bool
   +has_sources(const token_pair&): bool

   +enregister(const token_pair& src, const token_pair& handler, void * handler_addr): subscription

   +free_handler(size_t)
   +free_source(size_t)
   +free_handler(const token_pair&)
   +free_source(const token_pair&)

   +unregister(const subscription&)
}

event_queue *-- source_ref : "creates and manages"
event_queue *-- handler_ref : "creates and manages"

class source_base {
   -p_token: size_t

   +source_base()
   +~source_base()
   
   +source_base(const source_base) = delete
   #source_base(source_base&&)

   #event_source_token(): size_t
}

class source<Event> {
   +register_handler(handler<Event>&): subscription
   +unregister_handler(handler<Event>&)

   +fire(const Event&)
}

source_base <|-- source : "protected virtual"

class subscribable<Event> {
   subscribable(source<Event>&)
   subscribable()

   +register_handler(handler<Event>&): subscription
   +unregister_handler(handler<Event>&)

   -source: source<Event> *
}

class handler_base {
   handler_base();
   ~handler_base();

   handler_base(const handler_base&) = delete;
   handler_base(handler_base&&) = delete;

   #token: size_t;
}

abstract class handler<Event> {
   +{abstract} on(const Event&) = 0
}

handler_base <|-- handler : "protected virtual"

class broadcaster<Event> {
   +{abstract} on(const Event&)
}

handler <|-- broadcaster
source <|-- broadcaster

source ..o subscribable : "0..1 (no source / subscribable to source)"

note "token_pair is a pair of source/handler token ID \n (size_t) and type_index (event type)" as N1
```

\pagebreak

## draw

`draw` provides both low-level routines for drawing to canvases of characters, as well as `entity::component` types
for declaring appearances and behaviours for despawning if off screen. Currently absent is a specialized "animator" type
which cycles appearances over time; in practice this will be extremely easy for a game programmer to create themselves (as
a simple behaviour which just updates the relevant renderable's state during its tick() method) and
likely the cycling appearances will require updates to other parts of the entity state anyways. 

```plantuml
set namespaceSeparator ::
skinparam style strictuml
skinparam groupInheritance 2
skinparam classAttributeIconSize 0

title namespace mage::draw

class camera {
   +view_transform: math::mat3
   +clipping: math::aabb

   +world_clip_box(): math::aabb
   +render_scene(canvas& target, entity::scene&)
}

class character {
   +c: char
   +r: uint8_t
   +g: uint8_t
   +b: uint8_t
   +attr: uint32_t
}

abstract class canvas {
   +width: const size_t
   +height: const size_t

   +contains(ssize_t, ssize_t): bool
   +{abstract} at(size_t, size_t) : character& = 0

   +size(): size_t

   +subcanvas(size_t x, size_t y, size_t w, size_t h) : unique_ptr<canvas>
   +blit(const canvas&);
   +fill(character)

   +clone() : unique_ptr<canvas>

   #{abstract} do_subcanvas(size_t, size_t, size_t, size_t) : unique_ptr<canvas> 
   #{abstract} do_blit(const canvas&)
   #{abstract} do_fill(character)
}


canvas <|-- basic_subcanvas
canvas <|-- memory_backed_canvas 
canvas <|-- memory_backed_subcanvas 
canvas *- character : "width*height"

entity::component <|-- renderer 
entity::affects_bounding_box <|-- renderer 

class renderer {
   +add_renderable(shared_ptr<renderable>&&)
   +remove_renderable(const renderable*)

   +get_bounding_box() : math::aabb
   +has_bounding_box() : bool

   +rendered() : event::subscribable<event::empty_event>
}

class render_target {
   +texture: canvas&
   +texture_map : math::mat3
   +view_map : math::mat3
}

render_target o-- canvas

renderer *-- renderable

enum rounding_mode {
   PreserveSize
   PreservePosition
}

abstract class renderable {
   +{abstract} draw(render_target&) = 0
   +{abstract} get_bounding_box() : const math::aabb& = 0
   +{abstract} get_rounding_mode() : rounding_mode

   +enabled: bool
   +height: size_t
}

renderable <|-- fill_renderable
renderable <|-- texture_renderable

class fill_renderable {
   +box: math::aabb
   +content: character

   +{abstract} draw(render_target&)
   +{abstract} get_bounding_box(): const math::aabb&
}

class texture_renderable {
   +box: math::aabb
   +content: unique_ptr<const canvas>

   +{abstract} draw(render_target&)
   +{abstract} get_bounding_box(): const math::aabb&
}

entity::behaviour <|-- despawn_if_offscreen

class despawn_if_offscreen {
   +timeout: const unsigned = 10;

   #{abstract} tick()
   #{abstract} on_attach()
}
```

## ui

`ui` provides the actual backends for interacting with the system (via ncurses/SDL/whatever), as well as a large
helper class for composing the non-game-world parts of the rendered game in an immediate-mode style (and may, time permitting be
extended with routines for doing full immediate-mode UIs a-la ImGui, although for now the game programmer must dispatch
input themselves)

```plantuml
set namespaceSeparator ::
skinparam style strictuml
skinparam groupInheritance 2
skinparam classAttributeIconSize 0

title namespace mage::ui

class environment_cfg {
   +screen: screen_backend *
   +input: input_backend *
   +timebase: timebase_backend *
}

environment_cfg o-- screen_backend
environment_cfg o-- input_backend
environment_cfg o-- timebase_backend

abstract class screen_backend {
   +{abstract} begin_frame(): draw::canvas& = 0
   +{abstract} end_frame()
}

abstract class timebase_backend {
   +{abstract} loop() = 0;
}

enum input_state {
   Pressed,
   Released,
   Held,
   Unpressed

   +operator bool()
}

abstract class input_backend {
   +{abstract} key_state(int keycode): input_state = 0
   +{abstract} mouse_button_state(int mousebutton): input_state = 0
   +{abstract} mouse_pos(): math::vec2 = 0
}

screen_backend <|-- ncurses_backend
input_backend <|-- ncurses_backend
timebase_backend <|-- ncurses_backend

class ncurses_backend {
   -active_canvas: unique_ptr<terminal_canvas>
   -last_keystates: input_state[]
   -last_mousestates: input_state[]
   -last_mousepos: math::vec2

   +{abstract} begin_frame(): draw::canvas&
   +{abstract} end_frame()

   +{abstract} loop() = 0

   +{abstract} key_state(int keycode): input_state
   +{abstract} mouse_button_state(int mousebutton)
   +{abstract} mouse_pos(): math::vec2
}

draw::memory_backed_canvas <|-- terminal_canvas 

class terminal_canvas {
   +sync_with_curses()
}

class UI {
   -UI()
   +UI(const UI&) = delete;
   +UI(UI&&) = default;
   --panel stack--

   +open_vsplit(size_t height, bool from_bottom=true)
   +open_hsplit(size_t width, bool from_right=true)
   +next_split()
   +close_split()

   +open_window(size_t x, size_t y, size_t w, size_t h)
   +close_window()
   -- camera-based drawing--

   +fill_with_scene(const draw::camera&, entity::scene&)
   -- text line-based drawing--

   +add_text<Args...>(Args&& ...formattables)
   +add_text_centred<Args...>(Args&& ...formattables)
   +add_text_rightaligned<Args...>(Args&& ...formattables)
   +same_line()

   -- text attributes --
   +text_r(): uint8_t&
   +text_g(): uint8_t&
   +text_b(): uint8_t&
   +text_attr(): uint32_t&

   -- manual text positioning--

   +set_cursor(math::ivec2)
   +get_cursor(): math::ivec2

   +get_panel_size(): math::ivec2

   +{static} UI begin_entire_frame()
   +{static} UI begin_subframe(draw::canvas& frame)
}
```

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
  expected to make their own routines for calculating velocities of player entities.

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

(p.s. I'm aware this is two pages longer than it should be but keep in mind the UMLs don't really play nice with pandoc and so there's a nontrivial amount of whitespace...)
