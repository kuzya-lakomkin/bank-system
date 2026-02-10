FROM ubuntu:22.04

# Установка переменных окружения
ENV DEBIAN_FRONTEND=noninteractive
ENV QT_QPA_PLATFORM=xcb
ENV DISPLAY=:0

# Установка зависимостей
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    qt6-base-dev \
    qt6-tools-dev \
    qt6-tools-dev-tools \
    libqt6sql6-psql \
    postgresql-client \
    libpq-dev \
    libx11-dev \
    libxext-dev \
    libxtst-dev \
    && rm -rf /var/lib/apt/lists/*

# Создание пользователя
RUN useradd -m -s /bin/bash bankuser

# Создание рабочей директории
WORKDIR /app

# Копирование исходного кода
COPY . .

# Настройка прав
RUN chown -R bankuser:bankuser /app

# Переключение на пользователя
USER bankuser

# Сборка проекта
RUN mkdir -p build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    make -j$(nproc)

# Команда запуска
CMD ["./build/bank_system"]
