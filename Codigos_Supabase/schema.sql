CREATE TABLE public.usuarios (
  id uuid NOT NULL,
  nome text NOT NULL,
  email USER-DEFINED NOT NULL CHECK (POSITION(('@'::text) IN (email::text)) > 1),
  telefone text,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  perfil text NOT NULL DEFAULT 'cliente'::text CHECK (perfil = ANY (ARRAY['cliente'::text, 'admin'::text])),
  CONSTRAINT usuarios_pkey PRIMARY KEY (id),
  CONSTRAINT usuarios_id_fkey FOREIGN KEY (id) REFERENCES auth.users(id)
);



CREATE TABLE public.localizacoes (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  nome text NOT NULL,
  descricao text,
  endereco text,
  cidade text,
  estado text,
  cep text,
  ativo boolean NOT NULL DEFAULT true,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  CONSTRAINT localizacoes_pkey PRIMARY KEY (id)
);



CREATE TABLE public.armarios (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  localizacao_id uuid NOT NULL,
  identificador text NOT NULL,
  status USER-DEFINED NOT NULL DEFAULT 'disponivel'::status_armario,
  estado_fisico USER-DEFINED NOT NULL DEFAULT 'desconhecido'::status_fisico,
  ultimo_estado_fisico_em timestamp with time zone,
  ultima_falha_em timestamp with time zone,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  dispositivo_id uuid,
  locker_local_id integer CHECK (locker_local_id IS NULL OR locker_local_id >= 1 AND locker_local_id <= 2),
  CONSTRAINT armarios_pkey PRIMARY KEY (id),
  CONSTRAINT armarios_localizacao_id_fkey FOREIGN KEY (localizacao_id) REFERENCES public.localizacoes(id),
  CONSTRAINT armarios_dispositivo_id_fkey FOREIGN KEY (dispositivo_id) REFERENCES public.dispositivos(id)
);



CREATE TABLE public.dispositivos (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  localizacao_id uuid NOT NULL,
  identificador text NOT NULL,
  tipo USER-DEFINED NOT NULL DEFAULT 'controlador_locker'::tipo_dispositivo,
  status USER-DEFINED NOT NULL DEFAULT 'desconhecido'::status_dispositivo,
  ultimo_contato_em timestamp with time zone,
  rssi integer,
  versao_firmware text,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  mac_id text,
  CONSTRAINT dispositivos_pkey PRIMARY KEY (id),
  CONSTRAINT dispositivos_localizacao_id_fkey FOREIGN KEY (localizacao_id) REFERENCES public.localizacoes(id)
);



CREATE TABLE public.biometrias (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  usuario_id uuid NOT NULL,
  localizacao_id uuid NOT NULL,
  dispositivo_id uuid NOT NULL,
  sensor_id integer NOT NULL CHECK (sensor_id >= 1 AND sensor_id <= 162),
  status USER-DEFINED NOT NULL DEFAULT 'ativa'::status_biometria,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  CONSTRAINT biometrias_pkey PRIMARY KEY (id),
  CONSTRAINT biometrias_usuario_id_fkey FOREIGN KEY (usuario_id) REFERENCES public.usuarios(id),
  CONSTRAINT biometrias_localizacao_id_fkey FOREIGN KEY (localizacao_id) REFERENCES public.localizacoes(id),
  CONSTRAINT biometrias_dispositivo_localizacao_fk FOREIGN KEY (dispositivo_id) REFERENCES public.dispositivos(id),
  CONSTRAINT biometrias_dispositivo_localizacao_fk FOREIGN KEY (localizacao_id) REFERENCES public.dispositivos(localizacao_id)
);



CREATE TABLE public.sessoes (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  usuario_id uuid NOT NULL,
  armario_id uuid NOT NULL,
  biometria_id uuid,
  status USER-DEFINED NOT NULL DEFAULT 'solicitada'::status_sessao,
  inicio_sessao timestamp with time zone,
  fim_sessao timestamp with time zone,
  ciclos_tentar_novamente integer NOT NULL DEFAULT 0 CHECK (ciclos_tentar_novamente >= 0),
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  CONSTRAINT sessoes_pkey PRIMARY KEY (id),
  CONSTRAINT sessoes_usuario_id_fkey FOREIGN KEY (usuario_id) REFERENCES public.usuarios(id),
  CONSTRAINT sessoes_armario_id_fkey FOREIGN KEY (armario_id) REFERENCES public.armarios(id),
  CONSTRAINT sessoes_biometria_id_fkey FOREIGN KEY (biometria_id) REFERENCES public.biometrias(id)
);



CREATE TABLE public.comandos (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  armario_id uuid NOT NULL,
  usuario_id uuid,
  sessao_id uuid,
  dispositivo_id uuid NOT NULL,
  tipo USER-DEFINED NOT NULL,
  status USER-DEFINED NOT NULL DEFAULT 'pendente'::status_comando,
  tentativas integer NOT NULL DEFAULT 0 CHECK (tentativas >= 0),
  max_tentativas integer NOT NULL DEFAULT 3 CHECK (max_tentativas > 0),
  mensagem_erro text,
  payload jsonb NOT NULL DEFAULT '{}'::jsonb,
  diagnostico jsonb NOT NULL DEFAULT '{}'::jsonb,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  atualizado_em timestamp with time zone NOT NULL DEFAULT now(),
  executado_em timestamp with time zone,
  expira_em timestamp with time zone,
  CONSTRAINT comandos_pkey PRIMARY KEY (id),
  CONSTRAINT comandos_armario_id_fkey FOREIGN KEY (armario_id) REFERENCES public.armarios(id),
  CONSTRAINT comandos_usuario_id_fkey FOREIGN KEY (usuario_id) REFERENCES public.usuarios(id),
  CONSTRAINT comandos_sessao_id_fkey FOREIGN KEY (sessao_id) REFERENCES public.sessoes(id),
  CONSTRAINT comandos_dispositivo_id_fkey FOREIGN KEY (dispositivo_id) REFERENCES public.dispositivos(id)
);


CREATE TABLE public.eventos (
  id uuid NOT NULL DEFAULT gen_random_uuid(),
  armario_id uuid,
  usuario_id uuid,
  sessao_id uuid,
  comando_id uuid,
  dispositivo_id uuid,
  tipo USER-DEFINED NOT NULL,
  descricao text,
  origem USER-DEFINED NOT NULL,
  diagnostico jsonb NOT NULL DEFAULT '{}'::jsonb,
  criado_em timestamp with time zone NOT NULL DEFAULT now(),
  criado_local_em timestamp with time zone,
  sincronizado_em timestamp with time zone,
  CONSTRAINT eventos_pkey PRIMARY KEY (id),
  CONSTRAINT eventos_usuario_id_fkey FOREIGN KEY (usuario_id) REFERENCES public.usuarios(id),
  CONSTRAINT eventos_sessao_id_fkey FOREIGN KEY (sessao_id) REFERENCES public.sessoes(id),
  CONSTRAINT eventos_armario_id_fkey FOREIGN KEY (armario_id) REFERENCES public.armarios(id),
  CONSTRAINT eventos_comando_id_fkey FOREIGN KEY (comando_id) REFERENCES public.comandos(id),
  CONSTRAINT eventos_dispositivo_id_fkey FOREIGN KEY (dispositivo_id) REFERENCES public.dispositivos(id)
);
