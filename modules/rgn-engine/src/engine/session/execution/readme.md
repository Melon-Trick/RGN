# Session execution stages

Private session orchestration, not a second movement or action implementation.
`StepContext` borrows the session, actor and observed input for one synchronous
update. It owns only that frame's optional physical result. `ActionStep` and
`MovementStep` borrow this common context; output publication has one owner.
No stage stores the context or changes the public service layout.

Proposal admission checks the existing action contract and reservation service.
Completion releases the execution once, then handles failure, interruption or
certified landing. Only a successful physical landing can continue with ordinary
movement in the same frame. Kinematic acknowledgements retain their original
return behavior. Occupied reservations remain owned after rejected movement.

The shared action system, controllers, model and reservation contracts remain
the feature implementations. These stages express sequencing, not selectable
algorithms. New stages must pass the local cognitive complexity limit of 25,
`coordination` and `session-actions` consumers.

Movement admission validates observation and route provenance before selecting
the existing model/reservation/controller executor. Rejection retains occupied
reservations. Segment completion preserves braking until rest, then either marks
arrival or admits the next action with its capabilities and payload budget.
