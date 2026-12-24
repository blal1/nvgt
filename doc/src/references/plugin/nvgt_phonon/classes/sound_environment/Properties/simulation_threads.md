# simulation_threads
The number of threads Steam Audio uses to trace reflection rays.

`int simulation_threads;`

## Remarks:
The default is half of the machine's processor threads, and values are clamped between 1 and 64. These threads compete with the audio thread, so more is not always better.

Changing this rebuilds the environment's simulator the next time the simulation is idle and `update()` is called, so reflections briefly drop out until they have been simulated again. Avoid changing it every frame.
