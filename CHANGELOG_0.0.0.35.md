# Dark Cloud 2 PC Port 0.0.0.35 (TEST)

## Fixed
- **The sewer camera no longer passes through the overhead pipes** (new setting `game.rea_camera_hits_pipes`, "Camera hits sewer pipes", ON by default). In the Underground Water Channel the riveted pipes, the pipe arches and the other overhead shapes exist only in the render models. The map's camera collision (`-c`) and the characters' collision (`-a`) both leave them out, so retail's camera went straight through them. When a sewer map model loads, the port now keeps its opaque triangles that sit wholly 60+ units above the tile floor (the lowest pipes start at 68) and adds them to the camera's collision. This covers every d01 floor, back floors included.
- Camera only: the player's collision is unchanged, so you still walk under the pipes exactly as before. Water and other see-through surfaces are never added.

## Notes
- The new triangles are used by the zoom camera path. `game.rea_camera_collide_all` (ON by default) runs that path at 1x too. With collide-all off, the pipes still stop the camera when zoomed out past 1x (R3/wheel) and during mouse turns.
