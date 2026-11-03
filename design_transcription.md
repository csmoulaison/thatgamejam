# Design Transcription

## Overview

- Made for a 2-week game jam.
- The player builds a machine out of several types of components placed on a grid.
- The machine's purpose is to maximize a value function relating to non-player human characters that walk around on the grid.

## Setting / Theme

- The player is an artificial intelligence trying to maximize humanity's value function.
- The game is a satire: it comments on the absurdity of reductive ways of seeing human flourishing.

## World / Grid

- The game takes place on a hexagonal grid.
- Grid spaces have varying heights.
- Some spaces are empty and cannot be traversed.

## Humans (NPCs)

- Non-player human characters walk around on the grid.
- Humans behave simply: every so often, a human walks to a random adjacent hex.
- Humans move between hex spaces, but on continuous timing, independent of the machine's turns.
- A human's color reflects the value they have consumed (see Value).
- Humans spread color to adjacent humans. Unlike humans dislike being near each other but still influence each other when adjacent.
- Humans start as a blank slate, with no innate culture. (Open: this may become level-dependent in the future.)

## Value

- **Value** is the resource the machine distributes. It abstracts economic prosperity, base human needs (food, water), and culture all at once.
- Value comes from sources and is consumed by humans.
- **Source placement:** value sources of different colors are spread across the level so that the geometric efficiency of the player's machine is weighed against the culture-versus-prosperity concerns. For example:
  - In some layouts it is easy to get a lot of one color (e.g. red) to an area, but not other colors.
  - In others it is easiest to supply many different colors to a particular area.
  - These layouts change how the player deals with diffusion of value.
- Each unit of value has a coordinate in RGB color space.
- A human with no value is a dull, dark gray.
- As a human consumes value, its color diffuses into them.
  - A human who consumes only red value becomes a saturated red.
  - A human with all three channels maxed out is bright white.
- **Prosperity:** a human's contribution to the level's value function is proportional to the maximum of their three color channels.
- **Likeness:** how alike two humans are is measured by simple linear (Euclidean) distance between their colors in RGB space. A fully white human clashes with others by the same rule as any other color.
- **Cultural diffusion:** less saturated humans are more culturally diffuse, and culturally diffuse humans tend to get along with one another.
- Trade-off:
  - Maxing out a single channel is the most resource-efficient way to maximize a human's prosperity.
  - Cultural diffusion is a lazy allocation strategy: it produces more universal agreeableness between humans at the cost of less efficient value allocation.
  - Cultural diffusion is the counter-incentive to efficient resource management.
  - Under linear distance, middle gray (the center of the color cube) is the culturally optimal color, but not the value-optimal one. This tension is intended.
  - In a universally diffuse culture, maxing out every human to white keeps everyone matching while maximizing prosperity. Without resource constraints, this would be a perfect, uncomplicated strategy; resource scarcity is what prevents it.
- Later in the game, the player gets machines that can combine colors of value.

## Goals / Value Function

- Each level has a value function relating to the humans that the player tries to maximize.
- The value function gets more complicated as levels progress.
- Goals accumulate across levels, so the player has to juggle multiple concerns at once.

## Levels

The game has a small number of levels.

1. **Value distribution.** The player distributes value among the humans. The value function is based on each human's prosperity.
2. **Togetherness.** Introduces the idea that humans want to be together. The task is to pack humans as tightly together as possible.
3. **Like and unlike humans.** Introduces likeness between humans, based on their color. The value function rewards like humans being close to one another and far from unlike humans.
4. **Conduits.** Introduces conduits (see Machine Components). Conduits distribute value efficiently but spread culture non-locally, breaking up the separation between cultures. The player must balance cultural homogeneity against efficient value allocation. This level comes near the end of the game.

## Machine Components

Components sit on the grid. Types include:

- **Sticky component:** can be switched between sticky and not sticky. When sticky, it moves along with the objects it is stuck to.
- **Rotator component:** rotates clockwise or counterclockwise, as selected.
- **Conduit (introduced in level 4):** has multiple terminals and instantly distributes value from one terminal to the others. Conduits behave much like humans: they take on the value they are surrounded by and diffuse it into nearby humans. Because value is culture, this spreads color between humans non-locally. Conduits losing their uniqueness as the sole spreaders of culture is intentional.
- **Color combiner (later in the game):** combines colors of value.

## Sequencer

- Every component behavior is triggered through a sequencer tool.
- Example: the player sets the sticky component to stick or not stick by clicking any of the four slots in a four-slot sequence.

## Turn Structure

- The machine advances in rhythmic turns.
- Each turn, the machine's behaviors fire in order according to the sequencer choices.
- Humans are not part of the turn structure (see Humans).

## Implementation

- **Hex coordinates:** axial coordinates. The third cube coordinate is derived from the axial coordinates whenever it's needed.
- **Rendering:** SDF raymarching renderer on the GPU.
- **Graphics API / platform:** OpenGL ES 3.0, targeting the web via Emscripten.
- **Status:** the basics of the renderer are already implemented.
