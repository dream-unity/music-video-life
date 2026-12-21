# True Nature · Life

This repository supplies animal movement for *The Living Shore*. The renderer draws these layers on the same clock as the changing coast and the recorded song.

| Location | Responsibility |
| --- | --- |
| `studio/draft/flight.h` | Flight paths, poses and wing motion |
| `studio/draft/fauna.h` | Creature poses, movement and scene timing |
| `studio/draft/fauna/creatures.png` | Original creature artwork |

## Building the film

Use the [music-video studio](https://github.com/dream-unity/music-video/tree/main/studio) to assemble this source with Environment and Evolution. From the music-video checkout, run `python3 studio/assemble.py ../shore-build`. The build uses the commits in `studio/visuals.lock.json`. To test a new revision, update the life pin in your local music-video checkout and assemble into a new directory.

Preview the opening flight, the dinosaur crossing, the migrating mammals and the returning eagle in sequence. Keep each movement tied to song time so seeking works in either direction. The browser plays the finished release without fetching this repository.
