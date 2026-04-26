#!/usr/bin/python3
import argparse
import struct
import random
import sys
import os
from datetime import datetime, timedelta

STUDENT_INFO = "Шидловский Степан Александрович, гр. N3153"
VARIANT = "2-8-19-5"

def generate_datetime_substring() -> str:
    """Генерирует случайную валидную дату и время в формате HH:MM:SS dd.mm.yyyy"""
    start_date = datetime(2000, 1, 1)
    end_date = datetime(2030, 12, 31)
    delta_days = (end_date - start_date).days
    random_date = start_date + timedelta(days=random.randint(0, delta_days))
    random_time = timedelta(seconds=random.randint(0, 86399))
    dt = random_date + random_time
    return dt.strftime("%H:%M:%S %d.%m.%Y")

def generate_random_string() -> bytes:
    """Генерирует строку UTF-8, содержащую подстроку даты/времени, без нулевого байта в конце."""
    dt_str = generate_datetime_substring()
    chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,!?;:-_"
    prefix = "".join(random.choice(chars) for _ in range(random.randint(0, 25)))
    suffix = "".join(random.choice(chars) for _ in range(random.randint(0, 25)))
    full_str = f"{prefix}{dt_str}{suffix}"
    return full_str.encode("utf-8")

def main():
    parser = argparse.ArgumentParser(
        description="Генератор тестовых данных для ЛР4 (Вариант 2-8-19-5)",
        add_help=False
    )
    parser.add_argument("-v", action="store_true", help="Вывести информацию о варианте и завершиться")
    parser.add_argument("-n", type=int, help="Количество строк для генерации")
    parser.add_argument("file_name", nargs="?", help="Путь к выходному файлу")
    args = parser.parse_args()

    # Обработка флага -v
    if args.v:
        print(STUDENT_INFO)
        print(f"Вариант: {VARIANT}")
        sys.exit(0)

    # Проверка обязательного аргумента
    if not args.file_name:
        print("Ошибка: не задано имя файла.", file=sys.stderr)
        sys.exit(1)

    # Определение количества строк
    n = args.n if args.n is not None else random.randint(10, 1000)
    if n < 0:
        print("Ошибка: количество строк не может быть отрицательным.", file=sys.stderr)
        sys.exit(1)

    try:
        # Генерация строк
        strings = [generate_random_string() for _ in range(n)]

        # Генерация перестановки индексов
        indices = list(range(n))
        random.shuffle(indices)

        # Расчет смещений и подготовка областей данных
        header_size = 4 + 6 * n  # cnt + N пар (индекс+смещение)
        current_offset = header_size
        offsets = []
        data_blocks = []

        for i in range(n):
            # Случайная область данных перед каждой парой (длина, строка)
            data_size = random.randint(0, 128)
            data_blocks.append(os.urandom(data_size))

            current_offset += data_size
            offsets.append(current_offset)  # o_i указывает на начало поля n_i
            current_offset += 4 + len(strings[i])  # 4 байта на длину + сама строка

        # Запись в файл
        with open(args.file_name, "wb") as f:
            # cnt
            f.write(struct.pack("<I", n))

            # Пары индекс-смещение
            for idx, off in zip(indices, offsets):
                f.write(struct.pack("<H", idx))
                f.write(struct.pack("<I", off))

            # Области данных, длины и строки
            for i in range(n):
                f.write(data_blocks[i])
                f.write(struct.pack("<I", len(strings[i])))
                f.write(strings[i])

        print(f"Успешно сгенерировано {n} строк в файл: {args.file_name}")
        sys.exit(0)

    except PermissionError:
        print(f"Ошибка: нет прав на запись в файл '{args.file_name}'.", file=sys.stderr)
        sys.exit(1)
    except Exception as e:
        print(f"Ошибка выполнения: {e}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()