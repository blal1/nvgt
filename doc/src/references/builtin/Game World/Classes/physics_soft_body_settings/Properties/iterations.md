# iterations
How many steps each update is divided into for the soft body, 5 by default.

`uint physics_soft_body_settings::iterations;`

## Remarks:
It must be between 1 and 100. With more iterations a soft body stretches less, but takes longer to calculate. The functions that create a cloth, ball or rope set it to a higher value that suits them. It can be changed later with `physics_soft_body::iterations`.