# The chips

None of them knows about the MicroBee, so another machine could use them.

| | |
| --- | --- |
| `crtc6545` | `CRTCWrite()` and `CRTCRead()` its registers. `c.shape` is what they say the picture is. `CRTCScan()` moves the beam to a time, and `c.seen` says if the light pen sees an address. Register 31 looks at just one address |
| `z80pio` | `PIOWrite()` and `PIORead()` are data, and `PIOControl()` the control port. `PIOInput()` sets the lines from outside, and `p.sent` is called with what is sent. `PIOInterrupt()`, `PIOAcknowledge()` and `PIOReturn()` are for the Z80 |
| `mc146818` | The clock. It counts from the time that it is given, and keeps a difference when it is set |
| `wd1793` | The disk controller, as in `trs-80`. A WD2793 is the same to a program |

Each has a `test` directory.
