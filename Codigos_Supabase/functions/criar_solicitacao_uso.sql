declare
    v_armario public.armarios%rowtype;
    v_dispositivo public.dispositivos%rowtype;
    v_biometria public.biometrias%rowtype;

    v_sessao_id uuid;
    v_comando_id uuid;

    v_status_sessao public.status_sessao;
    v_tipo_comando public.tipo_comando;
    v_precisa_cadastro boolean;
begin
    select *
    into v_armario
    from public.armarios
    where id = p_armario_id
    for update;

    if v_armario.id is null then
        raise exception 'Armário não encontrado.';
    end if;

    if v_armario.dispositivo_id is null or v_armario.locker_local_id is null then
        raise exception 'Armário não está vinculado a um dispositivo e porta física local.';
    end if;

    if v_armario.status <> 'disponivel' then
        raise exception 'Armário não está disponível. Status atual: %', v_armario.status;
    end if;

    if exists (
        select 1
        from public.sessoes s
        where s.armario_id = p_armario_id
          and s.status not in ('finalizada', 'cancelada', 'falha')
    ) then
        raise exception 'Já existe uma sessão aberta para este armário.';
    end if;

    if exists (
        select 1
        from public.comandos c
        where c.armario_id = p_armario_id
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

    select *
    into v_biometria
    from public.biometrias b
    where b.usuario_id = p_usuario_id
      and b.dispositivo_id = v_dispositivo.id
      and b.status = 'ativa'
    order by b.criado_em desc
    limit 1;

    if v_biometria.id is null then
        v_status_sessao := 'aguardando_cadastro_biometria';
        v_tipo_comando := 'cadastrar_biometria';
        v_precisa_cadastro := true;
    else
        v_status_sessao := 'aguardando_verificacao_biometria';
        v_tipo_comando := 'verificar_biometria_inicio';
        v_precisa_cadastro := false;
    end if;

    insert into public.sessoes (
        usuario_id,
        armario_id,
        biometria_id,
        status
    )
    values (
        p_usuario_id,
        p_armario_id,
        v_biometria.id,
        v_status_sessao
    )
    returning id into v_sessao_id;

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
        p_armario_id,
        p_usuario_id,
        v_sessao_id,
        v_dispositivo.id,
        v_tipo_comando,
        'pendente',
        0,
        3,
        jsonb_build_object(
            'origem', 'site',
            'acao', 'inicio_uso',
            'armario_id', p_armario_id,
            'dispositivo_id', v_dispositivo.id,
            'locker_local_id', v_armario.locker_local_id,
            'biometria_id', v_biometria.id,
            'sensor_id_esperado', v_biometria.sensor_id,
            'precisa_cadastro_biometrico', v_precisa_cadastro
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
        origem
    )
    values (
        p_armario_id,
        p_usuario_id,
        v_sessao_id,
        v_comando_id,
        v_dispositivo.id,
        'sessao_solicitada',
        'Usuário solicitou uso imediato do armário.',
        'site'
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', v_sessao_id,
        'comando_id', v_comando_id,
        'armario_id', p_armario_id,
        'dispositivo_id', v_dispositivo.id,
        'locker_local_id', v_armario.locker_local_id,
        'status_sessao', v_status_sessao,
        'tipo_comando', v_tipo_comando,
        'precisa_cadastro_biometrico', v_precisa_cadastro,
        'sensor_id_esperado', v_biometria.sensor_id
    );
end;
