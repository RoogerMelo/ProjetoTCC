declare
    v_sessao public.sessoes%rowtype;
    v_armario public.armarios%rowtype;
    v_dispositivo public.dispositivos%rowtype;
    v_ultimo_comando public.comandos%rowtype;

    v_tipo_comando public.tipo_comando;
    v_novo_comando_id uuid;
    v_sensor_id_esperado integer;

    v_max_ciclos integer := 3;
begin
    select *
    into v_sessao
    from public.sessoes
    where id = p_sessao_id
      and usuario_id = p_usuario_id
    for update;

    if v_sessao.id is null then
        raise exception 'Sessão não encontrada para este usuário.';
    end if;

    if v_sessao.status <> 'aguardando_nova_tentativa' then
        raise exception 'Sessão não está aguardando nova tentativa. Status atual: %', v_sessao.status;
    end if;

    if v_sessao.ciclos_tentar_novamente >= v_max_ciclos then
        update public.sessoes
        set status = 'aguardando_suporte',
            atualizado_em = now()
        where id = p_sessao_id;

        update public.armarios
        set status = 'manutencao_requerida',
            atualizado_em = now(),
            ultima_falha_em = now()
        where id = v_sessao.armario_id;

        raise exception 'Limite de tentativas atingido. Sessão enviada para suporte.';
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_sessao.armario_id
    for update;

    if v_armario.id is null then
        raise exception 'Armário da sessão não encontrado.';
    end if;

    if v_armario.dispositivo_id is null or v_armario.locker_local_id is null then
        raise exception 'Armário sem dispositivo_id ou locker_local_id configurado.';
    end if;

    select *
    into v_dispositivo
    from public.dispositivos
    where id = v_armario.dispositivo_id
      and tipo = 'controlador_locker'
      and status <> 'bloqueado';

    if v_dispositivo.id is null then
        raise exception 'Dispositivo controlador não encontrado ou bloqueado.';
    end if;

    select *
    into v_ultimo_comando
    from public.comandos
    where sessao_id = p_sessao_id
      and tipo in ('verificar_biometria_inicio', 'verificar_biometria_retirada')
      and status = 'falhou'
    order by atualizado_em desc
    limit 1;

    if v_ultimo_comando.id is null then
        raise exception 'Nenhum comando biométrico falho encontrado para esta sessão.';
    end if;

    v_tipo_comando := v_ultimo_comando.tipo;

    if exists (
        select 1
        from public.comandos c
        where c.armario_id = v_sessao.armario_id
          and c.status in ('pendente', 'em_execucao')
    ) then
        raise exception 'Já existe comando pendente ou em execução para este armário.';
    end if;

    select b.sensor_id
    into v_sensor_id_esperado
    from public.biometrias b
    where b.id = v_sessao.biometria_id
      and b.dispositivo_id = v_dispositivo.id
      and b.status = 'ativa'
    limit 1;

    if v_sessao.biometria_id is not null and v_sensor_id_esperado is null then
        raise exception 'Biometria ativa da sessão não encontrada para este dispositivo.';
    end if;

    update public.sessoes
    set status = case
            when v_tipo_comando = 'verificar_biometria_inicio'
                then 'aguardando_verificacao_biometria'::public.status_sessao
            else
                'encerramento_solicitado'::public.status_sessao
        end,
        ciclos_tentar_novamente = ciclos_tentar_novamente + 1,
        atualizado_em = now()
    where id = p_sessao_id;

    update public.armarios
    set status = 'em_uso',
        atualizado_em = now()
    where id = v_sessao.armario_id
      and status not in ('bloqueado', 'manutencao_requerida');

    insert into public.comandos (
        armario_id,
        usuario_id,
        sessao_id,
        dispositivo_id,
        tipo,
        status,
        tentativas,
        max_tentativas,
        payload,
        expira_em
    )
    values (
        v_sessao.armario_id,
        p_usuario_id,
        p_sessao_id,
        v_dispositivo.id,
        v_tipo_comando,
        'pendente',
        0,
        3,
        jsonb_build_object(
            'origem', 'site',
            'acao', 'tentar_novamente_biometria',
            'armario_id', v_sessao.armario_id,
            'dispositivo_id', v_dispositivo.id,
            'locker_local_id', v_armario.locker_local_id,
            'biometria_id', v_sessao.biometria_id,
            'sensor_id_esperado', v_sensor_id_esperado,
            'ciclo', v_sessao.ciclos_tentar_novamente + 1
        ),
        now() + interval '5 minutes'
    )
    returning id into v_novo_comando_id;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico
    )
    values (
        v_sessao.armario_id,
        p_usuario_id,
        p_sessao_id,
        v_novo_comando_id,
        v_dispositivo.id,
        'biometria_validada',
        'Nova tentativa de verificação biométrica solicitada pelo usuário.',
        'site',
        jsonb_build_object(
            'tipo_comando', v_tipo_comando,
            'sensor_id_esperado', v_sensor_id_esperado,
            'locker_local_id', v_armario.locker_local_id,
            'ciclo_tentativa', v_sessao.ciclos_tentar_novamente + 1
        )
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', p_sessao_id,
        'comando_id', v_novo_comando_id,
        'tipo_comando', v_tipo_comando,
        'status_sessao', case
            when v_tipo_comando = 'verificar_biometria_inicio'
                then 'aguardando_verificacao_biometria'
            else
                'encerramento_solicitado'
        end,
        'status_armario', 'em_uso',
        'locker_local_id', v_armario.locker_local_id,
        'sensor_id_esperado', v_sensor_id_esperado,
        'ciclo_tentativa', v_sessao.ciclos_tentar_novamente + 1
    );
end;
set_atualizado_em
begin
    new.atualizado_em = now();
    return new;
end;
