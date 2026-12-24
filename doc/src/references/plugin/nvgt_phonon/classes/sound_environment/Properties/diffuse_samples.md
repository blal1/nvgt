# diffuse_samples
The number of rays traced for each diffuse (scattered) reflection at every bounce.

`int diffuse_samples;`

## Remarks:
The default is 32 and values are clamped between 1 and 4096. Higher values give smoother diffuse reverb at the cost of simulation time.

Changing this rebuilds the environment's simulator the next time the simulation is idle and `update()` is called, so reflections briefly drop out until they have been simulated again. Avoid changing it every frame.
