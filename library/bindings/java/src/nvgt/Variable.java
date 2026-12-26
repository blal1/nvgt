package nvgt;

import java.lang.ref.Reference;

/**
 * What a function must return that is declared to return a reference, such as int&amp;. Scripts can read and change it.
 *
 * <p>Create it once and return it as often as needed. The type can be that of a number or a boolean, an enumeration, "string", a value type such as "vector", or a handle such as "sound@". Only the methods of this class and {@link #close} work with it.
 */
public final class Variable extends NvgtObject {
	/** Null as the value is the default one of the type. */
	public Variable(Engine engine, String type, Object value) {
		super(engine, Native.create((arena, id) -> Native.VARIABLE_CREATE.call(engine.id, Native.string(arena, type), Values.of(arena, value), id)));
		Reference.reachabilityFence(value);
	}
	public Object value() {
		try {
			return Values.get(engine, (_, value) -> Native.VARIABLE_GET.call(id(), value));
		} finally {
			Reference.reachabilityFence(this);
		}
	}
	public void setValue(Object value) {
		use((arena, id) -> Native.VARIABLE_SET.call(id, Values.of(arena, value)));
		Reference.reachabilityFence(value);
	}
}
