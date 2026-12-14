# Codebook

Cozette throughout. Syntax colors are computed on your computer; the calculator never executes code.

## Python

```python
def displacement(v0, a, t):
    # Area under the velocity curve
    return v0 * t + 0.5 * a * t ** 2

print(displacement(3.0, 2.0, 5.0))
message = "A deliberately long line keeps its exact spacing and can be panned horizontally."
```

## Java

```java
public class Motion {
    public static void main(String[] args) {
        double[] speeds = { 2.0, 4.0, 6.0 };
        for (double v : speeds) {
            System.out.println("v = " + v);
        }
    }
}
```

## C and C++

```cpp
#include <stdio.h>

int main(void) {
    const double speed = 3.5;
    printf("speed = %.1f\n", speed);
    return 0;
}
```

## JavaScript

```js
const square = x => x * x;
const values = [1, 2, 3].map(square);
console.log("squares", values);
```

## Symbols

$$
\sum_{i=1}^{n} i = \frac{n(n+1)}{2}
$$

$$
\int_0^{\pi} \sin(x)\,dx = 2
$$
