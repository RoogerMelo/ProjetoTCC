declare
    v_sessao public.sessoes%rowtype;
    v_armario public.armarios%rowtype;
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

    if v_sessao.status <> 'aguardando_deposito' then
        raise exception 'Sessão não está aguardando depósito. Status atual: %', v_sessao.status;
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_sessao.armario_id
    for update;

    if v_armario.estado_fisico <> 'fechado' then
        raise exception 'O armário ainda não está fisicamente fechado. Estado físico atual: %', v_armario.estado_fisico;
    end if;

    update public.sessoes
    set status = 'ativa',
        inicio_sessao = coalesce(inicio_sessao, now())
    where id = p_sessao_id;

    update public.armarios
    set status = 'em_uso'
    where id = v_sessao.armario_id;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        tipo,
        descricao,
        origem
    )
    values (
        v_sessao.armario_id,
        p_usuario_id,
        p_sessao_id,
        'sessao_ativa',
        'Depósito confirmado pelo usuário e armário fechado.',
        'site'
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', p_sessao_id,
        'status_sessao', 'ativa',
        'status_armario', 'em_uso'
    );
end;
