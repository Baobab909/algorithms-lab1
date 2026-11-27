import random
import string

random.seed(42)

for n in [10000, 100000, 1000000]:
    words = [
        ''.join(random.choices(string.ascii_lowercase, k=12))
        for _ in range(n)
    ]

    with open(f'tests/test_{n}.txt', 'w') as f:
        for i, word in enumerate(words):
            f.write(f'+ {word} {i}\n')

        for word in words:
            f.write(f'{word}\n')

        random.shuffle(words)

        for word in words:
            f.write(f'- {word}\n')
