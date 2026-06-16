declare
    v_comando public.comandos%rowtype;
    v_armario public.armarios%rowtype;
    v_biometria_id uuid;
    v_novo_comando_id uuid;
begin
    select *
    into v_comando
    from public.comandos
    where id = p_comando_id
      and dispositivo_id = p_dispositivo_id
    for update;

    if v_comando.id is null then
        raise exception 'Comando não encontrado para este dispositivo.';
    end if;

    if v_comando.status <> 'em_execucao' then
        raise exception 'Comando não está em execução. Status atual: %', v_comando.status;
    end if;

    if v_comando.tipo <> 'cadastrar_biometria' then
        raise exception 'Comando não é de cadastro biométrico. Tipo atual: %', v_comando.tipo;
    end if;

    if p_sensor_id is null or p_sensor_id < 1 or p_sensor_id > 162 then
        raise exception 'sensor_id inválido: %', p_sensor_id;
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_comando.armario_id;

    if v_armario.id is null then
        raise exception 'Armário vinculado ao comando não encontrado.';
    end if;

    if v_armario.locker_local_id is null then
        raise exception 'Armário sem locker_local_id configurado.';
    end if;

    if exists (
        select 1
        from public.biometrias b
        where b.dispositivo_id = p_dispositivo_id
          and b.sensor_id = p_sensor_id
          and b.usuario_id <> v_comando.usuario_id
          and b.status = 'ativa'
    ) then
        raise exception 'sensor_id já está vinculado a outro usuário neste dispositivo.';
    end if;

    select b.id
    into v_biometria_id
    from public.biometrias b
    where b.usuario_id = v_comando.usuario_id
      and b.dispositivo_id = p_dispositivo_id
      and b.status = 'ativa'
    limit 1;

    if v_biometria_id is null then
        insert into public.biometrias (
            usuario_id,
            localizacao_id,
            dispositivo_id,
            sensor_id,
            status
        )
        values (
            v_comando.usuario_id,
            v_armario.localizacao_id,
            p_dispositivo_id,
            p_sensor_id,
            'ativa'
        )
        returning id into v_biometria_id;
    end if;

    update public.comandos
    set status = 'concluido',
        executado_em = now(),
        diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
    where id = p_comando_id;

    update public.sessoes
    set biometria_id = v_biometria_id,
        status = 'aguardando_verificacao_biometria'
    where id = v_comando.sessao_id;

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
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.id,
        v_comando.dispositivo_id,
        'cadastro_biometria_sucesso',
        'Cadastro biométrico concluído pelo ESP32.',
        'esp32',
        coalesce(p_diagnostico, '{}'::jsonb)
    );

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
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.dispositivo_id,
        'verificar_biometria_inicio',
        'pendente',
        0,
        3,
        jsonb_build_object(
            'origem', 'supabase',
            'acao', 'verificar_biometria_apos_cadastro',
            'biometria_id', v_biometria_id,
            'sensor_id', p_sensor_id,
            'sensor_id_esperado', p_sensor_id,
            'locker_local_id', v_armario.locker_local_id
        ),
        now() + interval '5 minutes'
    )
    returning id into v_novo_comando_id;

    return jsonb_build_object(
        'ok', true,
        'comando_id', p_comando_id,
        'status_comando', 'concluido',
        'biometria_id', v_biometria_id,
        'novo_comando_id', v_novo_comando_id,
        'novo_tipo_comando', 'verificar_biometria_inicio',
        'status_sessao', 'aguardando_verificacao_biometria',
        'sensor_id_esperado', p_sensor_id,
        'locker_local_id', v_armario.locker_local_id
    );
end;
