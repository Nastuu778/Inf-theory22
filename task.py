import os
import struct

def compress(data: bytes, window_size: int = 255) -> bytes:
    """
    Сжимает данные по алгоритму LZ77.
    """
    if window_size > 255:
        raise ValueError("Window size must be <= 255 for this implementation")
        # Мы храним offset в 1 байте → максимум 255

    compressed = bytearray()
    i = 0
    n = len(data)

    while i < n:
        best_len = 0
        best_offset = 0

        # Окно поиска: от max(0, i - window_size) до i (не включая i)
        start = max(0, i - window_size)
        for j in range(start, i):
            length = 0
            # Сравниваем, насколько далеко совпадает подстрока
            while i + length < n and data[j + length] == data[i + length]:
                length += 1
                if length >= 255:  # Ограничиваем длину (1 байт)
                    break
            if length > best_len:
                best_len = length
                best_offset = i - j  # Расстояние назад

        # Если нашли достаточно длинное совпадение — кодируем как ссылку
        if best_len >= 3:
            next_char = data[i + best_len] if i + best_len < n else 0
            # Формат ссылки: [offset][length][next_char] — 3 байта
            compressed.append(best_offset & 0xFF)
            compressed.append(best_len & 0xFF)
            compressed.append(next_char)
            i += best_len + 1  # Пропускаем совпадение + следующий символ
        else:
            # Сырой байт (обычный байт не ссылка): маркер 0xFF(255) + сам байт → 2 байта!
            compressed.append(0xFF)
            compressed.append(data[i])
            i += 1

    return bytes(compressed)


def decompress(compressed: bytes, original_size: int) -> bytes:
    """
    Распаковывает данные, сжатые функцией compress().
    """
    decompressed = bytearray()
    i = 0
    while i < len(compressed) and len(decompressed) < original_size:
        if compressed[i] == 0xFF:
            # Сырой байт: пропускаем маркер и читаем следующий байт
            i += 1
            if i >= len(compressed):
                break
            decompressed.append(compressed[i])
            i += 1
        else:
            # Чтение ссылки: offset, length, next_char
            offset = compressed[i]
            length = compressed[i + 1]
            next_char = compressed[i + 2]
            i += 3

            # Проверка: можем ли вернуться на offset байт назад?
            pos = len(decompressed) - offset
            if pos < 0:
                raise ValueError("Invalid offset in compressed data")

            # Копируем length байт из уже распакованной части
            for _ in range(length):
                if len(decompressed) >= original_size:
                    break
                decompressed.append(decompressed[pos])
                pos += 1

            # Добавляем следующий символ (если ещё не достигли конца)
            if len(decompressed) < original_size:
                decompressed.append(next_char)

    # Обрезаем до точного размера (на всякий случай)
    return bytes(decompressed[:original_size])


def main():
    print("LZ77 Archiver")
    action = input("Choose action (c = compress, d = decompress): ").strip().lower()
    filename = input("Enter filename: ").strip()

    if not os.path.isfile(filename):
        print("File not found!")
        return

    if action == 'c':
        # --- СЖАТИЕ ---
        try:
            window = int(input("Enter window size (1-255, default 255): ") or 255)
            if not (1 <= window <= 255):
                raise ValueError
        except ValueError:
            print("Invalid window size. Using 255.")
            window = 255

        with open(filename, 'rb') as f:
            data = f.read()

        original_size = len(data)
        print(f"Input file size: {original_size} bytes")

        compressed_data = compress(data, window)
        compressed_size = len(compressed_data) + 6  # +6 байт: заголовок (размер оригинала + размер окна)

        out_name = filename + '.lz77'
        with open(out_name, 'wb') as f:
            f.write(struct.pack('<I', original_size))
            f.write(struct.pack('<H', window))        
            f.write(compressed_data)

        print(f"Compressed file size: {compressed_size} bytes")
        ratio = compressed_size / original_size if original_size > 0 else 0
        print(f"Compression ratio: {ratio:.2%} ({'good' if ratio < 1 else 'worse!'})")

    elif action == 'd':
        # --- РАСПАКОВКА ---
        with open(filename, 'rb') as f:
            header = f.read(6)
            if len(header) < 6:
                print("Invalid archive: too short")
                return
            # Читаем заголовок
            orig_size = struct.unpack('<I', header[:4])[0]  # исходный размер
            window = struct.unpack('<H', header[4:6])[0]    # окно (для информации)
            compressed_data = f.read()

        print(f"Archive size: {len(header) + len(compressed_data)} bytes")
        print(f"Expected output size: {orig_size} bytes")

        try:
            decompressed = decompress(compressed_data, orig_size)
        except Exception as e:
            print(f"Decompression error: {e}")
            return
        
        base_name = filename.rsplit('.lz77', 1)[0]
        if base_name.lower().endswith('.bmp'):
            # Если оригинал был .bmp — сохраняем как *_restored.bmp
            out_name = base_name.replace('.bmp', '_restored.bmp')
        else:
            out_name = base_name + '_restored.bmp'

        with open(out_name, 'wb') as f:
            f.write(decompressed)

        restored_size = len(decompressed)
        print(f"Restored file size: {restored_size} bytes")

        if restored_size == orig_size:
            print("File restored correctly (size matches).")
        else:
            print("WARNING: Restored size differs from original!")

    else:
        print("Invalid action. Use 'c' or 'd'.")


if __name__ == '__main__':
    main()