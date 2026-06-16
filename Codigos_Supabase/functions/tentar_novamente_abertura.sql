declare
    v_sessao public.sessoes%rowtype;
    v_armario public.armarios%rowtype;
    v_dispositivo public.dispositivos%rowtype;

    v_comando_id uuid;
    v_tipo_comando public.tipo_comando;
    v_novo_status public.status_sessao;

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

    if v_sessao.status not in ('falha_abertura', 'aguardando_nova_tentativa') then
        raise exception 'Sessão não está liberada para nova tentativa. Status atual: %', v_sessao.status;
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

        insert into public.eventos (
            armario_id,
            usuario_id,
            sessao_id,
            tipo,
            descricao,
            origem,
            diagnostico
        )
        values (
            v_sessao.armario_id,
            p_usuario_id,
            p_sessao_id,
            'falha_abertura',
            'Limite de novas tentativas atingido. Armário enviado para suporte.',
            'site',
            jsonb_build_object(
                'ciclos_tentar_novamente', v_sessao.ciclos_tentar_novamente,
                'max_ciclos', v_max_ciclos
            )
        );

        raise exception 'Limite de novas tentativas atingido. Armário enviado para suporte.';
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

    if v_armario.status in ('bloqueado', 'manutencao_requerida') then
        raise exception 'Armário não permite nova tentativa. Status atual: %', v_armario.status;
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

    if v_sessao.inicio_sessao is null then
        v_tipo_comando := 'abrir_para_deposito';
        v_novo_status := 'aguardando_abertura';
    else
        v_tipo_comando := 'abrir_para_retirada';
        v_novo_status := 'aguardando_retirada';
    end if;

    update public.sessoes
    set status = v_novo_status,
        ciclos_tentar_novamente = ciclos_tentar_novamente + 1,
        atualizado_em = now()
    where id = p_sessao_id;

    update public.armarios
    set status = 'em_uso',
        atualizado_em = now()
    where id = v_sessao.armario_id
      and status = 'erro_temporario';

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
            'acao', 'tentar_novamente_abertura',
            'armario_id', v_sessao.armario_id,
            'dispositivo_id', v_dispositivo.id,
            'locker_local_id', v_armario.locker_local_id,
            'ciclo', v_sessao.ciclos_tentar_novamente + 1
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
        'Usuário solicitou nova tentativa de abertura.',
        'site',
        jsonb_build_object(
            'ciclo_tentativa', v_sessao.ciclos_tentar_novamente + 1,
            'tipo_comando', v_tipo_comando,
            'locker_local_id', v_armario.locker_local_id
        )
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', p_sessao_id,
        'comando_id', v_comando_id,
        'status_sessao', v_novo_status,
        'status_armario', 'em_uso',
        'tipo_comando', v_tipo_comando,
        'ciclo_tentativa', v_sessao.ciclos_tentar_novamente + 1,
        'armario_id', v_sessao.armario_id,
        'dispositivo_id', v_dispositivo.id,
        'locker_local_id', v_armario.locker_local_id
    );
end;
