# `toggle_crouch`

Toggles whether the character is in a crouching state.

```nvgt
void toggle_crouch() final;
```

## Remarks

A crouching character moves at `crouch_speed`, never runs, and makes steps of the length `crouch_step_length`. The character is not prevented from standing up under a low ceiling, so check this before you call the method.

