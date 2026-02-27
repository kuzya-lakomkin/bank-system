-- Файл: init.sql
-- SQL запросы для банковской системы

-- Создание таблицы банков
CREATE TABLE IF NOT EXISTS banks (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL UNIQUE,
    ownership VARCHAR(100) NOT NULL,
    address VARCHAR(500) NOT NULL,
    phone VARCHAR(50),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Создание таблицы вкладов
CREATE TABLE IF NOT EXISTS deposits (
    id SERIAL PRIMARY KEY,
    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,
    type VARCHAR(100) NOT NULL,
    rate DECIMAL(5,2) NOT NULL CHECK (rate >= 0 AND rate <= 100),
    min_amount DECIMAL(15,2) DEFAULT 0,
    term_months INTEGER DEFAULT 12,
    features TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Создание таблицы кредитов
CREATE TABLE IF NOT EXISTS credits (
    id SERIAL PRIMARY KEY,
    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,
    type VARCHAR(100) NOT NULL,
    rate DECIMAL(5,2) NOT NULL CHECK (rate >= 0 AND rate <= 100),
    max_amount DECIMAL(15,2) NOT NULL CHECK (max_amount >= 0),
    term_years INTEGER NOT NULL CHECK (term_years > 0),
    min_income DECIMAL(15,2) DEFAULT 0,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Создание таблицы карт
CREATE TABLE IF NOT EXISTS cards (
    id SERIAL PRIMARY KEY,
    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,
    type VARCHAR(100) NOT NULL,
    annual_fee DECIMAL(10,2) NOT NULL CHECK (annual_fee >= 0),
    cashback DECIMAL(5,2) NOT NULL CHECK (cashback >= 0 AND cashback <= 100),
    grace_period_days INTEGER DEFAULT 55,
    additional_services TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Создание таблицы пользователей
CREATE TABLE IF NOT EXISTS users (
    id SERIAL PRIMARY KEY,
    login VARCHAR(50) UNIQUE NOT NULL,
    password_hash VARCHAR(128) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Вставка тестового пользователя (admin/admin)
INSERT INTO users (login, password_hash) 
VALUES ('admin', '8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918')
ON CONFLICT (login) DO NOTHING;

-- Запросы для банков
-- :name_insert_bank:
INSERT INTO banks (name, ownership, address, phone) 
VALUES (:name, :ownership, :address, :phone) 
RETURNING id;

-- :name_select_bank_by_id:
SELECT * FROM banks WHERE id = :id;

-- :name_select_bank_by_name:
SELECT * FROM banks WHERE name = :name;

-- :name_select_all_banks:
SELECT * FROM banks ORDER BY name;

-- :name_update_bank:
UPDATE banks SET 
ownership = :ownership, address = :address, phone = :phone 
WHERE name = :name;

-- :name_delete_bank:
DELETE FROM banks WHERE name = :name;

-- :name_check_bank_exists:
SELECT COUNT(*) FROM banks WHERE name = :name;

-- Запросы для вкладов
-- :name_insert_deposit:
INSERT INTO deposits (bank_id, type, rate, min_amount, term_months, features) 
VALUES (:bank_id, :type, :rate, :min_amount, :term_months, :features);

-- :name_select_deposits_by_bank:
SELECT d.*, b.name as bank_name FROM deposits d 
JOIN banks b ON d.bank_id = b.id 
WHERE b.name = :bank_name 
ORDER BY d.rate DESC;

-- :name_select_best_deposit:
SELECT b.name as bank_name, d.type, d.rate, d.term_months 
FROM deposits d 
JOIN banks b ON d.bank_id = b.id 
ORDER BY d.rate DESC LIMIT 1;

-- :name_average_deposit_rate:
SELECT AVG(rate) as avg_rate FROM deposits;

-- Запросы для кредитов
-- :name_insert_credit:
INSERT INTO credits (bank_id, type, rate, max_amount, term_years, min_income) 
VALUES (:bank_id, :type, :rate, :max_amount, :term_years, :min_income);

-- :name_select_credits_by_bank:
SELECT c.*, b.name as bank_name FROM credits c 
JOIN banks b ON c.bank_id = b.id 
WHERE b.name = :bank_name 
ORDER BY c.rate ASC;

-- :name_select_best_credit:
SELECT b.name as bank_name, c.type, c.rate, c.term_years, c.max_amount 
FROM credits c 
JOIN banks b ON c.bank_id = b.id 
ORDER BY c.rate ASC LIMIT 1;

-- :name_average_credit_rate:
SELECT AVG(rate) as avg_rate FROM credits;

-- Запросы для карт
-- :name_insert_card:
INSERT INTO cards (bank_id, type, annual_fee, cashback, grace_period_days, additional_services) 
VALUES (:bank_id, :type, :annual_fee, :cashback, :grace_period_days, :additional_services);

-- :name_select_cards_by_bank:
SELECT cr.*, b.name as bank_name FROM cards cr 
JOIN banks b ON cr.bank_id = b.id 
WHERE b.name = :bank_name 
ORDER BY cr.cashback DESC;

-- :name_average_cashback:
SELECT AVG(cashback) as avg_cashback FROM cards;

-- Запросы для пользователей
-- :name_insert_user:
INSERT INTO users (login, password_hash) VALUES (:login, :password_hash);

-- :name_select_user_by_login:
SELECT * FROM users WHERE login = :login;

-- :name_update_user_password:
UPDATE users SET password_hash = :password_hash WHERE login = :login;

-- :name_check_user_exists:
SELECT COUNT(*) FROM users WHERE login = :login;

-- Статистика
-- :name_bank_stats:
SELECT COUNT(*) as total_banks FROM banks;

-- :name_deposit_stats:
SELECT COUNT(*) as total_deposits, COUNT(DISTINCT type) as deposit_types FROM deposits;

-- :name_credit_stats:
SELECT COUNT(*) as total_credits, COUNT(DISTINCT type) as credit_types FROM credits;

-- :name_card_stats:
SELECT COUNT(*) as total_cards, COUNT(DISTINCT type) as card_types FROM cards;

-- Сравнение банков
-- :name_compare_banks:
SELECT b.name, b.ownership, b.address, 
COUNT(DISTINCT d.id) as deposit_count,
COUNT(DISTINCT c.id) as credit_count,
COUNT(DISTINCT cr.id) as card_count,
COALESCE(AVG(d.rate), 0) as avg_deposit_rate,
COALESCE(AVG(c.rate), 0) as avg_credit_rate
FROM banks b
LEFT JOIN deposits d ON b.id = d.bank_id
LEFT JOIN credits c ON b.id = c.bank_id
LEFT JOIN cards cr ON b.id = cr.bank_id
GROUP BY b.id, b.name, b.ownership, b.address
ORDER BY deposit_count DESC, avg_deposit_rate DESC;

-- Экспорт данных
-- :name_export_data:
SELECT b.name, b.ownership, b.address, b.phone,
COUNT(DISTINCT d.id) as deposit_count,
COUNT(DISTINCT c.id) as credit_count,
COUNT(DISTINCT cr.id) as card_count
FROM banks b
LEFT JOIN deposits d ON b.id = d.bank_id
LEFT JOIN credits c ON b.id = c.bank_id
LEFT JOIN cards cr ON b.id = cr.bank_id
GROUP BY b.id, b.name, b.ownership, b.address, b.phone
ORDER BY b.name;

-- Проверка существования таблицы
-- :name_table_exists:
SELECT EXISTS (
    SELECT 1 FROM information_schema.tables 
    WHERE table_schema = 'public' AND table_name = :tableName
);

-- Создание базы данных (используется при инициализации)
-- :name_create_database:
CREATE DATABASE :dbName;
