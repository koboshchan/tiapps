# AP CSA Cheat Sheet

Classes + Arrays

## Classes: fields
Like a Python class, but typed.

Instance variable = self.name.

Static count is shared by all Pets.

```java
public class Pet {
    private String name;
    private int age;
    private static int count = 0;
```

## Classes: constructor
Constructor = Python __init__.

this = Python self.

Continue inside Pet:
```java
public Pet(String name, int age) {
    this.name = name;
    this.age = age;
    count++;
}
```

## Classes: accessor
Accessor gets a value.
```java
public String getName() {
    return name;
}
```

## Classes: mutator
Mutator changes a value.
```java
public void setAge(int age) {
    this.age = age;
}
```

## Classes: string + object
toString = Python __str__.

Close the class after this method:
```java
    public String toString() {
        return name + " " + age;
    }
}
```

Create an object outside the class:
```java
Pet p = new Pet("Mochi", 3);
```

## Arrays: fixed size
Like a Python list, but fixed size.
```java
int[] a = new int[5];
// [0,0,0,0,0]

String[] s = new String[3];
// [null,null,null]

int[] b = {3, 1, 4};
```

## Arrays: length + last
No parentheses for array length.

Negative indexing does NOT work.
```java
b.length
b[b.length - 1]
// NOT b[-1]
```

## Arrays: indexed loop
Can change array items.
```java
for (int i = 0; i < b.length; i++) {
    b[i] *= 2;
}
```

## Arrays: enhanced loop
x is a read-only copy for this loop.
```java
for (int x : b) {
    System.out.println(x);
}
```

## Algorithm: sum
```java
int sum = 0;
for (int x : a) {
    sum += x;
}
```

## Algorithm: maximum
```java
int max = a[0];
for (int x : a) {
    if (x > max) {
        max = x;
    }
}
```

## Algorithm: count evens
```java
int count = 0;
for (int x : a) {
    if (x % 2 == 0) {
        count++;
    }
}
```

## Algorithm: reverse
```java
for (int i = a.length - 1;
     i >= 0; i--) {
}
```

## Strings: length
Use parentheses, unlike arrays.
```java
s.length()
```

## Strings: substring
Index 1 to 3; end is excluded.
```java
s.substring(1, 4)
```

Index 2 to end.
```java
s.substring(2)
```

## Strings: search + char
Returns -1 if missing.
```java
s.indexOf("a")
```

Returns char, not String.
```java
s.charAt(0)
```

## Strings: compare
Returns negative, zero, or positive.
```java
s.compareTo(t)
```

Use equals, not ==.
```java
s1.equals(s2)
```

## Math functions
```java
Math.abs(x);
Math.pow(a, b);
Math.sqrt(x);
```

## Math: random die
Integer from 1 to 6.
```java
(int)(Math.random() * 6) + 1
```

## Casting + division
```java
7 / 2 == 3;
(double) 7 / 2 == 3.5;
(int) 3.9 == 3
```

## Methods
```java
public static int add(int a, int b) {
    return a + b;
}
```

## Methods: void + static
void returns nothing.

static belongs to the class,
not one object.

## Parameters
Primitives are copied.

Object parameters point to
the same object.

## Access + scope
Private fields need getters
outside the class.

Local variables exist only
inside their { }.

## Bounds trap
Index b.length crashes:
ArrayIndexOutOfBoundsException.
