-- Sistema de Recrutamento e Seleção - versão corrigida (instalação de raiz)
-- Testada em MariaDB 10.11. Ficheiro único: criação da BD e conta da aplicação
SET NAMES utf8mb4;
SET SESSION sql_mode = 'STRICT_ALL_TABLES,NO_ENGINE_SUBSTITUTION';

CREATE DATABASE IF NOT EXISTS recrutamento
  CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE recrutamento;

-- ---------- Tabelas ----------
CREATE TABLE utilizador (
  id                 INT AUTO_INCREMENT PRIMARY KEY,
  nome_utilizador    VARCHAR(50)  NOT NULL UNIQUE,
  palavra_passe_hash VARCHAR(255) NOT NULL,
  perfil             ENUM('ADMINISTRADOR','RECRUTADOR','CANDIDATO') NOT NULL,
  ativo              BOOLEAN NOT NULL DEFAULT TRUE,
  CONSTRAINT chk_utilizador_nome CHECK (TRIM(nome_utilizador) <> ''),
  CONSTRAINT chk_utilizador_hash CHECK (TRIM(palavra_passe_hash) <> ''),
  CONSTRAINT chk_utilizador_perfil CHECK (perfil <> ''),
  CONSTRAINT chk_utilizador_ativo CHECK (ativo IN (0,1))
) ENGINE=InnoDB;

CREATE TABLE candidato (
  id              INT AUTO_INCREMENT PRIMARY KEY,
  utilizador_id   INT NOT NULL UNIQUE,
  nome            VARCHAR(150) NOT NULL,
  data_nascimento DATE NOT NULL,
  telefone        VARCHAR(20)  NOT NULL,
  email           VARCHAR(150) NOT NULL UNIQUE,
  morada          VARCHAR(255),
  FOREIGN KEY (utilizador_id) REFERENCES utilizador(id),
  CONSTRAINT chk_candidato_nome CHECK (TRIM(nome) <> ''),
  CONSTRAINT chk_candidato_email CHECK (email LIKE '%_@_%._%'),
  CONSTRAINT chk_candidato_telefone CHECK (telefone REGEXP '^[+]?[0-9 ]{9,19}$')
) ENGINE=InnoDB;

CREATE TABLE formacao (
  id           INT AUTO_INCREMENT PRIMARY KEY,
  candidato_id INT NOT NULL,
  instituicao  VARCHAR(150) NOT NULL,
  curso        VARCHAR(150) NOT NULL,
  nivel        VARCHAR(50),
  data_inicio  DATE,
  data_fim     DATE,
  CHECK (data_fim >= data_inicio),
  FOREIGN KEY (candidato_id) REFERENCES candidato(id) ON DELETE CASCADE,
  CONSTRAINT chk_formacao_texto CHECK (TRIM(instituicao) <> '' AND TRIM(curso) <> '')
) ENGINE=InnoDB;

CREATE TABLE experiencia (
  id           INT AUTO_INCREMENT PRIMARY KEY,
  candidato_id INT NOT NULL,
  empresa      VARCHAR(150) NOT NULL,
  funcao       VARCHAR(100) NOT NULL,
  data_inicio  DATE NOT NULL,
  data_fim     DATE,            -- NULL = emprego atual
  descricao    TEXT,
  CHECK (data_fim >= data_inicio),
  FOREIGN KEY (candidato_id) REFERENCES candidato(id) ON DELETE CASCADE,
  CONSTRAINT chk_experiencia_texto CHECK (TRIM(empresa) <> '' AND TRIM(funcao) <> '')
) ENGINE=InnoDB;

CREATE TABLE vaga (
  id           INT AUTO_INCREMENT PRIMARY KEY,
  titulo       VARCHAR(150) NOT NULL,
  departamento VARCHAR(100) NOT NULL,
  requisitos   TEXT NOT NULL,
  num_lugares  INT NOT NULL,
  prazo        DATE NOT NULL,
  estado       ENUM('ABERTA','FECHADA') NOT NULL DEFAULT 'ABERTA',
  CHECK (num_lugares > 0),
  CONSTRAINT chk_vaga_texto CHECK (TRIM(titulo) <> '' AND TRIM(departamento) <> '' AND TRIM(requisitos) <> ''),
  CONSTRAINT chk_vaga_estado CHECK (estado <> '')
) ENGINE=InnoDB;

CREATE TABLE candidatura (
  id               INT AUTO_INCREMENT PRIMARY KEY,
  candidato_id     INT NOT NULL,
  vaga_id          INT NOT NULL,
  data_candidatura DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  estado           ENUM('SUBMETIDA','EM_TRIAGEM','TESTE','ENTREVISTA',
                        'APROVADA','REJEITADA') NOT NULL DEFAULT 'SUBMETIDA',
  decidido_por     INT NULL,       -- recrutador que aprovou ou rejeitou
  data_decisao     DATETIME NULL,
  UNIQUE (candidato_id, vaga_id),
  CONSTRAINT fk_candidatura_decisor FOREIGN KEY (decidido_por) REFERENCES utilizador(id),
  FOREIGN KEY (candidato_id) REFERENCES candidato(id),
  FOREIGN KEY (vaga_id) REFERENCES vaga(id)
) ENGINE=InnoDB;

CREATE TABLE avaliacao (
  id             INT AUTO_INCREMENT PRIMARY KEY,
  candidatura_id INT NOT NULL,
  etapa          ENUM('TRIAGEM','TESTE','ENTREVISTA') NOT NULL,
  nota           DECIMAL(4,2) NOT NULL,
  observacoes    TEXT,
  data_avaliacao DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  recrutador_id  INT NOT NULL,
  UNIQUE (candidatura_id, etapa),
  CHECK (nota BETWEEN 0 AND 20),
  FOREIGN KEY (candidatura_id) REFERENCES candidatura(id),
  FOREIGN KEY (recrutador_id) REFERENCES utilizador(id)
) ENGINE=InnoDB;

-- ---------- Regras ----------
DELIMITER $$

CREATE TRIGGER utilizador_antes_atualizar BEFORE UPDATE ON utilizador
FOR EACH ROW
BEGIN
  IF NEW.perfil <> OLD.perfil AND (NEW.perfil = 'CANDIDATO' OR OLD.perfil = 'CANDIDATO')
     AND (EXISTS (SELECT 1 FROM candidato WHERE utilizador_id = OLD.id)
          OR EXISTS (SELECT 1 FROM avaliacao WHERE recrutador_id = OLD.id)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Perfil nao pode ser alterado: conta com historico';
  END IF;
END$$

CREATE TRIGGER candidato_antes_inserir BEFORE INSERT ON candidato
FOR EACH ROW
BEGIN
  IF NOT EXISTS (SELECT 1 FROM utilizador WHERE id = NEW.utilizador_id
                 AND perfil = 'CANDIDATO') THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A conta nao tem o perfil CANDIDATO';
  END IF;
  IF NEW.data_nascimento >= CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Data de nascimento invalida';
  END IF;
END$$

CREATE TRIGGER candidato_antes_atualizar BEFORE UPDATE ON candidato
FOR EACH ROW
BEGIN
  IF NEW.utilizador_id <> OLD.utilizador_id THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Nao se pode mudar a conta do candidato';
  END IF;
  IF NEW.data_nascimento >= CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Data de nascimento invalida';
  END IF;
END$$

CREATE TRIGGER experiencia_antes_inserir BEFORE INSERT ON experiencia
FOR EACH ROW
BEGIN
  IF NEW.data_inicio > CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A experiencia nao pode comecar no futuro';
  END IF;
END$$

CREATE TRIGGER experiencia_antes_atualizar BEFORE UPDATE ON experiencia
FOR EACH ROW
BEGIN
  IF NEW.data_inicio > CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A experiencia nao pode comecar no futuro';
  END IF;
END$$

CREATE TRIGGER vaga_antes_inserir BEFORE INSERT ON vaga
FOR EACH ROW
BEGIN
  IF NEW.prazo < CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'O prazo da vaga ja passou';
  END IF;
  SET NEW.estado = 'ABERTA';
END$$

CREATE TRIGGER vaga_antes_atualizar BEFORE UPDATE ON vaga
FOR EACH ROW
BEGIN
  IF OLD.estado = 'FECHADA' AND NEW.estado <> 'FECHADA' THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Uma vaga fechada nao pode ser reaberta';
  END IF;
  IF NEW.prazo <> OLD.prazo AND NEW.prazo < CURRENT_DATE THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'O novo prazo ja passou';
  END IF;
  IF NEW.num_lugares < (SELECT COUNT(*) FROM candidatura
                        WHERE vaga_id = OLD.id AND estado = 'APROVADA'
                        LOCK IN SHARE MODE) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Ha mais aprovados do que lugares';
  END IF;
END$$

CREATE TRIGGER candidatura_antes_inserir BEFORE INSERT ON candidatura
FOR EACH ROW
BEGIN
  IF NOT EXISTS (SELECT 1 FROM vaga WHERE id = NEW.vaga_id
                 AND estado = 'ABERTA' AND prazo >= CURRENT_DATE) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Vaga fechada ou fora do prazo';
  END IF;
  SET NEW.estado = 'SUBMETIDA';
  SET NEW.data_candidatura = NOW();
  SET NEW.decidido_por = NULL;
  SET NEW.data_decisao = NULL;
END$$

CREATE TRIGGER candidatura_antes_atualizar BEFORE UPDATE ON candidatura
FOR EACH ROW
BEGIN
  DECLARE lugares INT;
  DECLARE aprovados INT;

  IF NEW.candidato_id <> OLD.candidato_id OR NEW.vaga_id <> OLD.vaga_id THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Nao se pode mudar o candidato ou a vaga';
  END IF;
  IF NEW.data_candidatura <> OLD.data_candidatura THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Nao se pode mudar a data da candidatura';
  END IF;

  IF NEW.estado <> OLD.estado THEN
    IF NOT (
         (NEW.estado = 'REJEITADA' AND OLD.estado NOT IN ('APROVADA','REJEITADA'))
      OR (OLD.estado = 'SUBMETIDA'  AND NEW.estado = 'EM_TRIAGEM')
      OR (OLD.estado = 'EM_TRIAGEM' AND NEW.estado = 'TESTE')
      OR (OLD.estado = 'TESTE'      AND NEW.estado = 'ENTREVISTA')
      OR (OLD.estado = 'ENTREVISTA' AND NEW.estado = 'APROVADA')
    ) THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Mudanca de estado invalida';
    END IF;

    -- so avanca quem tem a nota da etapa que esta a concluir
    IF NEW.estado <> 'REJEITADA' AND OLD.estado <> 'SUBMETIDA'
       AND NOT EXISTS (SELECT 1 FROM avaliacao WHERE candidatura_id = OLD.id
             AND etapa = IF(OLD.estado = 'EM_TRIAGEM', 'TRIAGEM', OLD.estado)) THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Falta a avaliacao da etapa actual';
    END IF;

    IF NEW.estado = 'APROVADA' THEN
      -- o bloqueio da linha da vaga serializa as aprovacoes
      SELECT num_lugares INTO lugares FROM vaga WHERE id = NEW.vaga_id FOR UPDATE;
      -- na propria tabela: LOCK IN SHARE MODE (FOR UPDATE provoca o erro 1442)
      SELECT COUNT(*) INTO aprovados FROM candidatura
        WHERE vaga_id = NEW.vaga_id AND estado = 'APROVADA' LOCK IN SHARE MODE;
      IF aprovados >= lugares THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Todos os lugares ja estao preenchidos';
      END IF;
    END IF;
  END IF;

  IF NEW.estado <> OLD.estado AND NEW.estado IN ('APROVADA','REJEITADA') THEN
    IF NOT EXISTS (SELECT 1 FROM utilizador WHERE id = NEW.decidido_por
                   AND perfil = 'RECRUTADOR' AND ativo) THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A decisao exige um recrutador ativo';
    END IF;
    SET NEW.data_decisao = NOW();
  ELSEIF NOT (NEW.decidido_por <=> OLD.decidido_por)
      OR NOT (NEW.data_decisao <=> OLD.data_decisao) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Os dados da decisao nao podem ser alterados';
  END IF;
END$$

CREATE TRIGGER candidatura_antes_eliminar BEFORE DELETE ON candidatura
FOR EACH ROW
BEGIN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'As candidaturas nao podem ser eliminadas';
END$$

CREATE TRIGGER avaliacao_antes_inserir BEFORE INSERT ON avaliacao
FOR EACH ROW
BEGIN
  DECLARE estado_atual VARCHAR(20);
  IF NOT EXISTS (SELECT 1 FROM utilizador WHERE id = NEW.recrutador_id
                 AND perfil = 'RECRUTADOR' AND ativo) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'So um recrutador ativo regista notas';
  END IF;
  SELECT estado INTO estado_atual FROM candidatura
    WHERE id = NEW.candidatura_id LOCK IN SHARE MODE;
  IF estado_atual IS NULL
     OR estado_atual <> IF(NEW.etapa = 'TRIAGEM', 'EM_TRIAGEM', NEW.etapa) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A candidatura nao esta nesta etapa';
  END IF;
  SET NEW.data_avaliacao = NOW();
END$$

CREATE TRIGGER avaliacao_antes_atualizar BEFORE UPDATE ON avaliacao
FOR EACH ROW
BEGIN
  DECLARE estado_atual VARCHAR(20);
  IF NEW.candidatura_id <> OLD.candidatura_id OR NEW.etapa <> OLD.etapa THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Nao se pode mudar a candidatura ou a etapa';
  END IF;
  IF NOT EXISTS (SELECT 1 FROM utilizador WHERE id = NEW.recrutador_id
                 AND perfil = 'RECRUTADOR' AND ativo) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'So um recrutador ativo regista notas';
  END IF;
  SELECT estado INTO estado_atual FROM candidatura
    WHERE id = NEW.candidatura_id LOCK IN SHARE MODE;
  IF estado_atual IS NULL
     OR estado_atual <> IF(NEW.etapa = 'TRIAGEM', 'EM_TRIAGEM', NEW.etapa) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'A candidatura nao esta nesta etapa';
  END IF;
  SET NEW.data_avaliacao = NOW();
END$$

CREATE TRIGGER avaliacao_antes_eliminar BEFORE DELETE ON avaliacao
FOR EACH ROW
BEGIN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'As avaliacoes nao podem ser eliminadas';
END$$

DELIMITER ;

-- ---------- Relatorios ----------
CREATE OR REPLACE VIEW vw_candidatos_por_vaga AS
SELECT v.id AS vaga_id, v.titulo, COUNT(c.id) AS total_candidatos
FROM vaga v LEFT JOIN candidatura c ON c.vaga_id = v.id
GROUP BY v.id, v.titulo;

CREATE OR REPLACE VIEW vw_classificacao AS
SELECT c.vaga_id, c.id AS candidatura_id, p.nome, c.estado,
       ROUND(AVG(a.nota), 2) AS media,
       COUNT(a.id) AS etapas_avaliadas
FROM candidatura c
JOIN candidato p ON p.id = c.candidato_id
JOIN avaliacao a ON a.candidatura_id = c.id
GROUP BY c.vaga_id, c.id, p.nome, c.estado;

CREATE OR REPLACE VIEW vw_admitidos AS
SELECT v.id AS vaga_id, v.titulo, p.nome, p.email, p.telefone
FROM candidatura c
JOIN vaga v ON v.id = c.vaga_id
JOIN candidato p ON p.id = c.candidato_id
WHERE c.estado = 'APROVADA';

CREATE OR REPLACE VIEW vw_vagas_abertas AS
SELECT id, titulo, departamento, requisitos, num_lugares, prazo
FROM vaga
WHERE estado = 'ABERTA' AND prazo >= CURRENT_DATE;

-- ---------- Conta da aplicacao e permissoes ----------
-- Para activar: substituir <<SUBSTITUIR>> pela palavra-passe e apagar
-- a linha com /* e a linha com */ (deste bloco).

-- Conta da aplicação C++ com o mínimo de privilégios (executar como root).
-- Substitua a palavra-passe antes de executar. Não a escreva no código-fonte.
CREATE USER IF NOT EXISTS 'recrutamento_app'@'localhost'
  IDENTIFIED BY 'c123';

GRANT SELECT, INSERT, UPDATE ON recrutamento.utilizador TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON recrutamento.candidato TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON recrutamento.formacao TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON recrutamento.experiencia TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE, DELETE ON recrutamento.vaga TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON recrutamento.candidatura TO 'recrutamento_app'@'localhost';
GRANT SELECT, INSERT, UPDATE ON recrutamento.avaliacao TO 'recrutamento_app'@'localhost';
GRANT SELECT ON recrutamento.vw_candidatos_por_vaga TO 'recrutamento_app'@'localhost';
GRANT SELECT ON recrutamento.vw_classificacao TO 'recrutamento_app'@'localhost';
GRANT SELECT ON recrutamento.vw_admitidos TO 'recrutamento_app'@'localhost';
GRANT SELECT ON recrutamento.vw_vagas_abertas TO 'recrutamento_app'@'localhost';

-- Primeiro administrador: sem ele ninguém pode criar contas (RF02).
-- O hash tem de ser gerado pela própria aplicação (Argon2, bcrypt ou PBKDF2).
-- INSERT INTO recrutamento.utilizador (nome_utilizador, palavra_passe_hash, perfil)
-- VALUES ('admin', '<hash gerado pela aplicacao>', 'ADMINISTRADOR');

