declare
    v_sessao public.sessoes%rowtype;
    v_dispositivo public.dispositivos%rowtype;
    v_armario public.armarios%rowtype;
    v_comando_id uuid;
    v_sensor_id_esperado integer;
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

    if v_sessao.status <> 'ativa' then
        raise exception 'A sessão não está ativa. Status atual: %', v_sessao.status;
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_sessao.armario_id
    for update;

    if v_armario.id is null then
        raise exception 'Armário vinculado à sessão não encontrado.';
    end if;

    if v_armario.dispositivo_id is null then
        raise exception 'Armário não possui dispositivo_id configurado.';
    end if;

    if v_armario.locker_local_id is null then
        raise exception 'Armário não possui locker_local_id configurado.';
    end if;

    if exists (
        select 1
        from public.comandos c
        where c.armario_id = v_sessao.armario_id
          and c.status in ('pendente', 'em_execucao')
    ) then
        raise exception 'Já existe comando pendente ou em execução para este armário.';
    end if;


    select *
    into v_dispositivo
    from public.dispositivos d
    where d.id = v_armario.dispositivo_id
      and d.tipo = 'controlador_locker'
      and d.status <> 'bloqueado';

    if v_dispositivo.id is null then
        raise exception 'Dispositivo controlador não encontrado ou bloqueado.';
    end if;

    select b.sensor_id
    into v_sensor_id_esperado
    from public.biometrias b
    where b.id = v_sessao.biometria_id
      and b.dispositivo_id = v_dispositivo.id
      and b.status = 'ativa'
    limit 1;

    if v_sessao.biometria_id is null then
        raise exception 'Sessão não possui biometria vinculada.';
    end if;

    if v_sensor_id_esperado is null then
        raise exception 'Biometria ativa da sessão não encontrada para este dispositivo.';
    end if;

 
    update public.sessoes
    set status = 'encerramento_solicitado',
        atualizado_em = now()
    where id = p_sessao_id;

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
        'verificar_biometria_retirada',
        'pendente',
        0,
        3,
        jsonb_build_object(
            'origem', 'site',
            'acao', 'encerramento_sessao',
            'armario_id', v_sessao.armario_id,
            'dispositivo_id', v_dispositivo.id,
            'locker_local_id', v_armario.locker_local_id,
            'biometria_id', v_sessao.biometria_id,
            'sensor_id_esperado', v_sensor_id_esperado
        ),
        now() + interval '5 minutes'
    )
    returning id into v_comando_id;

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
        v_comando_id,
        v_dispositivo.id,
        'abertura_solicitada',
        'Usuário solicitou encerramento da sessão e retirada do objeto.',
        'site',
        jsonb_build_object(
            'locker_local_id', v_armario.locker_local_id,
            'sensor_id_esperado', v_sensor_id_esperado
        )
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', p_sessao_id,
        'comando_id', v_comando_id,
        'status_sessao', 'encerramento_solicitado',
        'tipo_comando', 'verificar_biometria_retirada',
        'armario_id', v_sessao.armario_id,
        'dispositivo_id', v_dispositivo.id,
        'locker_local_id', v_armario.locker_local_id,
        'sensor_id_esperado', v_sensor_id_esperado
    );
end;
