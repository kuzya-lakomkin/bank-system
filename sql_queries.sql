-- sql_queries.sql
-- SQL запросы для банковской системы

-- Получить ID банка по названию
-- :name - название банка
SELECT id FROM banks WHERE name = :name;

-- Получить название банка по ID
-- :id - ID банка
SELECT name FROM banks WHERE id = :id;

-- Получить ID пользователя по логину
-- :login - логин пользователя
SELECT id FROM users WHERE login = :login;

-- Проверить существование банка
-- :name - название банка
SELECT COUNT(*) FROM banks WHERE name = :name;

-- Получить банк с лучшим вкладом (максимальная ставка)
SELECT 
    b.id, 
    b.name, 
    b.ownership, 
    b.address, 
    b.phone, 
    MAX(d.rate) as max_rate, 
    d.type as deposit_type 
FROM banks b 
JOIN deposits d ON b.id = d.bank_id 
GROUP BY b.id, b.name, b.ownership, b.address, b.phone, d.type 
ORDER BY max_rate DESC 
LIMIT 1;

-- Получить банк с лучшим кредитом (минимальная ставка)
SELECT 
    b.id, 
    b.name, 
    b.ownership, 
    b.address, 
    b.phone, 
    MIN(c.rate) as min_rate, 
    c.type as credit_type 
FROM banks b 
JOIN credits c ON b.id = c.bank_id 
GROUP BY b.id, b.name, b.ownership, b.address, b.phone, c.type 
ORDER BY min_rate ASC 
LIMIT 1;

-- Сравнить банки (статистика по продуктам)
SELECT 
    b.*, 
    COUNT(DISTINCT d.id) as deposit_count, 
    COUNT(DISTINCT c.id) as credit_count, 
    COUNT(DISTINCT cr.id) as card_count, 
    COALESCE(AVG(d.rate), 0) as avg_deposit_rate, 
    COALESCE(AVG(c.rate), 0) as avg_credit_rate 
FROM banks b 
LEFT JOIN deposits d ON b.id = d.bank_id 
LEFT JOIN credits c ON b.id = c.bank_id 
LEFT JOIN cards cr ON b.id = cr.bank_id 
GROUP BY b.id, b.name, b.ownership, b.address, b.phone 
ORDER BY deposit_count DESC, avg_deposit_rate DESC;

-- Статистика системы
-- Общее количество банков
SELECT COUNT(*) FROM banks;

-- Средняя ставка по вкладам
SELECT AVG(rate) FROM deposits;

-- Средняя ставка по кредитам
SELECT AVG(rate) FROM credits;

-- Количество типов вкладов
SELECT COUNT(DISTINCT type) FROM deposits;

-- Количество типов кредитов
SELECT COUNT(DISTINCT type) FROM credits;

-- Средний кэшбэк по картам
SELECT AVG(cashback) FROM cards;

-- Общее количество вкладов
SELECT COUNT(*) FROM deposits;

-- Общее количество кредитов
SELECT COUNT(*) FROM credits;

-- Получить все банки
SELECT * FROM banks ORDER BY name;

-- Получить вклады для банка
-- :bank_id - ID банка
SELECT type, rate FROM deposits WHERE bank_id = :bank_id ORDER BY rate DESC;

-- Получить кредиты для банка
-- :bank_id - ID банка
SELECT type, rate, max_amount, term_years FROM credits WHERE bank_id = :bank_id ORDER BY rate ASC;

-- Получить карты для банка
-- :bank_id - ID банка
SELECT type, annual_fee, cashback FROM cards WHERE bank_id = :bank_id ORDER BY cashback DESC;

-- Проверить существование пользователя
-- :login - логин пользователя
SELECT COUNT(*) FROM users WHERE login = :login;

-- Получить хеш пароля и роль пользователя
-- :login - логин пользователя
SELECT password_hash, role FROM users WHERE login = :login;
