import { Link } from 'react-router-dom';

import Layout from '../components/Layout';

const ADMIN_SECTIONS = [
  {
    to: '/admin/armarios',
    title: 'Armarios',
    description: '',
  },
  {
    to: '/admin/dispositivos',
    title: 'Dispositivos ESP32',
    description: '',
  },
  {
    to: '/admin/sessoes',
    title: 'Sessoes',
    description: '',
  },
  {
    to: '/admin/comandos',
    title: 'Comandos',
    description: '',
  },
  {
    to: '/admin/eventos',
    title: 'Eventos e diagnostico',
    description: '',
  },
];

function Admin() {
  return (
    <Layout>
      <div className="page-stack admin-shell">
        <div className="page-header">
          <span className="page-eyebrow">Backoffice FastLocker</span>
          <h1>Painel administrativo</h1>
          <p className="page-subtitle">
            Area restrita
          </p>
        </div>

        <div className="grid-cards">
          {ADMIN_SECTIONS.map((section) => (
            <article key={section.to} className="card admin-overview-card">
              <span className="page-eyebrow">Modulo</span>
              <h2>{section.title}</h2>
              <p>{section.description}</p>
              <Link className="pill-link" to={section.to}>
                Abrir modulo
              </Link>
            </article>
          ))}
        </div>
      </div>
    </Layout>
  );
}

export default Admin;
