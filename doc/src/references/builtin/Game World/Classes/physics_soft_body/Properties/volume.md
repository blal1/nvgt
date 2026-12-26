# volume
The volume enclosed by the faces in cubic meters.

`const float physics_soft_body::volume;`

## Remarks:
This is 0 if the soft body isn't closed, such as a cloth. Compare it with the volume after creation to find out how much a ball is squeezed.