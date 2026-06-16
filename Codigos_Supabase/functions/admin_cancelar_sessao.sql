declare
    v_sessao public.sessoes%rowtype;
begin
    select *
    into v_sessao
    from public.sessoes
    where id = p_sessao_id
    for update;

    if v_sessao.id is null then
        raise exception 'Sessão não encontrada.';
    end if;

    update public.comandos
    set status = 'cancelado',
        mensagem_erro = p_motivo,
        atualizado_em = now()
    where sessao_id = p_sessao_id
      and status in ('pendente', 'em_execucao');

    update public.sessoes
    set status = 'cancelada',
        fim_sessao = coalesce(fim_sessao, now()),
        atualizado_em = now()
    where id = p_sessao_id;

    update public.armarios
    set status = 'disponivel',
        atualizado_em = now()
    where id = v_sessao.armario_id
      and status not in ('bloqueado', 'manutencao_requerida');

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
        v_sessao.usuario_id,
        p_sessao_id,
        'diagnostico',
        p_motivo,
        'site',
        jsonb_build_object(
            'acao', 'admin_cancelar_sessao',
            'status_anterior', v_sessao.status
        )
    );

    return jsonb_build_object(
        'ok', true,
        'sessao_id', p_sessao_id,
        'status_sessao', 'cancelada',
        'status_armario', 'disponivel'
    );
end;
