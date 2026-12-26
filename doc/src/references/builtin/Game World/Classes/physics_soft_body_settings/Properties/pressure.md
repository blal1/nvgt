# pressure
How strongly the content of a closed soft body presses outwards, 0 by default.

`float physics_soft_body_settings::pressure;`

## Remarks:
This makes a hollow body such as a ball or a balloon keep its form. The value divided by the volume is the pressure in pascals, so the more the body is squeezed, the more it resists. The more it weighs and the larger it is, the higher the value must be. `physics_soft_body_ball_create()` chooses one that suits its ball: lower it for a limp ball and raise it for a hard one.

The faces must enclose a volume without holes, otherwise an exception is thrown when the soft body is created.