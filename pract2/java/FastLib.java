/* Задача 12. Привязка Java к libfast через Foreign Function & Memory API.*/
import java.lang.foreign.*;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;

public class FastLib {
    private static final Linker LINKER = Linker.nativeLinker();
    private static final Arena ARENA = Arena.global();
    private static final SymbolLookup LIB =
        SymbolLookup.libraryLookup(Path.of("libfast.so").toAbsolutePath(), ARENA);

    private static MethodHandle fn(String name, FunctionDescriptor d) {
        return LINKER.downcallHandle(LIB.find(name).orElseThrow(), d);
    }

    private static final MethodHandle RND = fn("rnd", FunctionDescriptor.of(ValueLayout.JAVA_INT));
    private static final MethodHandle SRND = fn("srnd", FunctionDescriptor.ofVoid(ValueLayout.JAVA_INT));
    private static final MethodHandle SUM = fn("sum",
        FunctionDescriptor.of(ValueLayout.JAVA_DOUBLE, ValueLayout.ADDRESS, ValueLayout.JAVA_INT));
    private static final MethodHandle RSQRT = fn("rsqrt",
        FunctionDescriptor.of(ValueLayout.JAVA_FLOAT, ValueLayout.JAVA_FLOAT));
    private static final MethodHandle SMOOTH = fn("smooth",
        FunctionDescriptor.ofVoid(ValueLayout.ADDRESS, ValueLayout.JAVA_INT, ValueLayout.JAVA_DOUBLE));

    public static long rnd() throws Throwable { return Integer.toUnsignedLong((int) RND.invokeExact()); }
    public static void srnd(int seed) throws Throwable { SRND.invokeExact(seed); }
    public static float rsqrt(float x) throws Throwable { return (float) RSQRT.invokeExact(x); }

    public static double sum(double[] a) throws Throwable {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment seg = arena.allocateArray(ValueLayout.JAVA_DOUBLE, a);
            return (double) SUM.invokeExact(seg, a.length);
        }
    }

    public static double[] smooth(double[] a, double alpha) throws Throwable {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment seg = arena.allocateArray(ValueLayout.JAVA_DOUBLE, a);
            SMOOTH.invokeExact(seg, a.length, alpha);
            return seg.toArray(ValueLayout.JAVA_DOUBLE);
        }
    }

    public static void main(String[] args) throws Throwable {
        srnd((int) 2463534242L);
        System.out.println("rnd x3: " + rnd() + " " + rnd() + " " + rnd());
        System.out.println("sum([1.5, 2.5, 3]) = " + sum(new double[]{1.5, 2.5, 3}));
        System.out.println("rsqrt(16) = " + rsqrt(16f));
        System.out.println("smooth([1,2,3,4], 0.5) = "
            + java.util.Arrays.toString(smooth(new double[]{1, 2, 3, 4}, 0.5)));
    }
}
