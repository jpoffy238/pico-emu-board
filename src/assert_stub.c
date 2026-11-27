/* We build with -DNDEBUG (no console exists yet to print a real assert
 * message to, and ordinary assert() becomes a no-op under NDEBUG anyway -
 * see <assert.h>). But pico/assert.h's hard_assert() takes a different
 * path under NDEBUG: it calls this extern function instead of becoming a
 * no-op, so it still needs to exist even though we expect it's never
 * actually reachable in our own call graph (we only use the handful of
 * hardware_gpio/hardware_i2c functions that don't hit it - see
 * pico-emu-board's own notes on this). A plain hang is the same "fail
 * loudly enough to notice, not silently" behavior crt0.S's own
 * Default_Handler uses for an unexpected exception. */
void __attribute__((noreturn)) hard_assertion_failure(void) {
	for (;;) {
	}
}
